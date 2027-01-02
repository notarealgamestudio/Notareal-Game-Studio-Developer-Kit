// ICW open world: three districts joined by bus stops and the farm truck.
//   Lakewood (Convenience Store / Hounds / ICW), Prince Royal Plaza (Goodwill), Moonlight Holler (the farm games).
// 3D on the top screen, the phone (map, goal, dialogue) on the bottom. Every building has a marked door.
#include "icw.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#pragma GCC optimize("Os")   // the town fills most of EWRAM; size keeps the ROM inside it

#include "fa_arena_bin.h"
#include "fa_quickmart_bin.h"
#include "fa_cardshop_bin.h"
#include "fa_house_bin.h"
#include "fa_walton_bin.h"
#include "fa_vane_bin.h"
#include "fa_goodwill_bin.h"
#include "fa_binmart_bin.h"
#include "fa_binmart_jewel_bin.h"
#include "fa_vane_hdl_bin.h"
#include "fa_cardshop_som_bin.h"
#include "fa_trailer_bin.h"
#include "fa_daycare_bin.h"
#include "fa_shawns_bin.h"
#include "fa_buffet_bin.h"
#include "fa_pizza_bin.h"
#include "fa_pal_bin.h"
#include "fa_belts_bin.h"
#include "fa_janice_bin.h"
#include "fa_barn_bin.h"
#include "fa_farmhouse_bin.h"
#include "w_grass_bin.h"
#include "w_road_bin.h"
#include "w_road_ew_bin.h"
#include "w_walk_bin.h"
#include "w_field_bin.h"
#include "font_ui_bin.h"
#include "font_big_bin.h"
#include "street.h"
#include "econ.h"
#include "masters.h"
#include "dances.h"

#define CC_RGB(r, g, b) RGB15((r) >> 3, (g) >> 3, (b) >> 3)
void camera_reset(void) {}
int world_story; int world_quit_story; int icw_goto_slots;
int world_ending = 0;      /* 0 none, 1 burned the tapes, 2 kept the hustle */
int final_night = 0;       /* 0 idle, 1 final night active, 2 burned, 3 kept (probe hook) */
int night_dim = 168;   /* MS-15: deeper night with a cold blue lift under the sodium lamps */
/* The player of North Memphis: one original look, built with the same face painter the town uses (caw.c).
 * st_style (0..2) is changed at the barbers and rebuilt on the next frame. */
static Look player_body; static int player_body_ok, player_body_style = -1, player_body_suit = -1;
/* The street player body records into its own small pool. A haircut or the pimp suit rebuilds the body;
 * resetting this pool returns the old lists instead of growing the shared display-list pool on every
 * change, and the old 32x32 face texture is deleted so VRAM does not grow either. */
static u32 player_pool[8000];
const Look *player_look(void)
{
    if (st_style < 0 || st_style > 2) st_style = 0;
    if (!player_body_ok || player_body_style != st_style || player_body_suit != pimp_suit) {
        int oldtex = player_body.faceTex;
        rec_pool(player_pool, REC_WORDS(player_pool));
        if (pimp_suit) npc_look(&player_body, 0, 6, HAIR_SHORT, 0, 1, 0, 4, 4, 4, 1.02f, 1.0f);        // the crew's gift: sharp black suit
        else if (st_style == 0) npc_look(&player_body, 0, 6, HAIR_SHORT, 0, 1, 0, 4, 1, 5, 1.0f, 1.0f);   // a Black kid from North Memphis: black tee, jeans, white shoes
        else if (st_style == 1) npc_look(&player_body, 0, 7, HAIR_CURLY, 0, 1, 1, 9, 5, 5, 1.0f, 1.0f);  // curls, beard, hoodie, dark jeans
        else npc_look(&player_body, 0, 6, HAIR_BALD, 0, 1, 0, 2, 6, 5, 1.0f, 1.0f);                   // shaved head, jersey, black jeans
        rec_pool(NULL, 0);
        if (oldtex) glDeleteTextures(1, &oldtex);
        player_body_style = st_style;
        player_body_suit = pimp_suit;
        player_body_ok = 1;
    }
    return &player_body;
}
const char *world_goal;
const Look *town_look(int i);
void room_run(u16 *sub, int player, int id, const char *label);
void gamble_run(u16 *sub, int kind, const char *name);
void gamble_street_dice(u16 *sub);
void arcade_free(u16 *sub, int cab, int free);
extern int has_handheld;

enum { K_MATCH, K_HOLO, K_JOE, K_ROOM, K_LOCKED, K_STUDIO, K_SHOP, K_GAMBLE, K_FINAL };
typedef struct { float x0, z0, x1, z1, h; const void *tex; u8 r, g, b, face; const char *name; u8 kind, arg; } Bldg;   // face 0: door on the south wall, 1: north
typedef struct { float x, z; const char *label, *msg; u8 to; float ax, az; u8 need; } Exit;   // need: 1 + the story unlock that opens it, 0 always open
/* One person in the street. `lines` is the greeting, shown a line at a time on A. `q` is the question that
 * follows it: the phone then offers up to three answers, each with its own reply and a friendship step.
 * cast >= 100 is a townsperson (their look comes from town_look), love is the romance slot: 1 JANICE,
 * 2 HEMAVATI, 3 MARIAH. */
/* Personality archetypes (WP-7.151): every person in the town has one, and it colours how they greet you,
 * how they react to what you say and what they will talk about beyond their own question. */
enum { P_WARM, P_GRUFF, P_SHARP, P_NERVOUS, P_FLIRTY, P_PROUD, P_CHEERFUL, P_SLY, P_POLITE, P_TOUGH, P_TALKATIVE, P_DEADPAN, P_QUIRK, P_COUNT };
typedef struct {
    u8 cast; float x, z; const char *name; const char *lines[4];
    const char *q; const char *opt[3], *reply[3]; signed char fr[3]; u8 love, fs;
    /* the day: work and home are building indices in this district's list (-1 none). Every NpcDef must set
     * .work explicitly: an omitted field becomes 0, which is the first building in the district. Use -1 for
     * people with no job. From w0 to w1 the person walks to work, at night they walk home, the rest of the
     * time they drift around their own street. */
    signed char work, home; u8 sched, w0, w1;
    const char *warm;   // one more line, once you are friends (3 points)
    const char *friend[2];   // what a friend hears in place of the last two lines
    u8 fem;                  // 1: a woman. A romance needs the other half.
    u8 looki;                // 0: the town look that goes with the id, else 1 + the look number
    u8 pers;                 // P_* personality archetype (world.c): voice, reactions and second topic
    u8 act;                  // idle: 0 walks, 1 jook, 2 dice crate, 3 leaning, 4 Miami bounce, 5 reggaeton, 6 hooker
} NpcDef;
typedef struct { const char *name; int ground; const Bldg *b; int nb; const Exit *e; int ne; const NpcDef *n; int nn; u8 sky[3]; int bgm; float sx, sz; } District;
#define N_(a) (int)(sizeof a / sizeof a[0])

#include "town_data.h"



/* the car and the road out of each place.
 * end: 0 north (z=-40), 1 south (z=+40), 2 east (x=+40), 3 west (x=-40). axis: 0 the road runs north-south, 1 east-west.
 * to: the place reached by driving to that end. A pair points at each other with opposite ends, so the car always
 * arrives at the far end of the other place's road, facing in. */
typedef struct { float carx, carz, cara, lane; u8 axis, to[4]; } Road;   // lane: the road centre across the axis
/* to[0..3] is the place the road reaches at its north, south, east and west end (255 = no road that way), so
 * every direction you can drive goes somewhere different. You come in at the opposite end of the new road,
 * facing into the map. */
static const Road ROAD[NDIST] = {
    { 0.0f, 10.0f, 180, 0, 0, { 2, 1, 255, 3 } },        // Smokey City: north to Raleigh, south to Frayser, west to Hyde Park; east is blocked
    { 0.0f, -6.0f, 180, 0, 0, { 0, 255, 255, 255 } },    // Frayser: north to Smokey City
    { 2.8f, -8.0f, 180, 0, 0, { 255, 0, 255, 255 } },    // Raleigh: south to Smokey City
    { 28.0f, 2.8f, 90, 0, 1, { 255, 255, 0, 5 } },       // Hyde Park: east to Smokey City, west to Riverside
    { 0.0f, 10.0f, 180, 0, 0, { 5, 255, 255, 255 } },    // Whitehaven: north to Riverside, other roads closed
    { -28.0f, -2.0f, 90, 0, 1, { 6, 4, 3, 255 } },       // Riverside: north Pyramid, south Whitehaven, east Hyde, west shut
    { 0.0f, 10.0f, 180, 0, 0, { 255, 5, 255, 255 } },    // Pyramid: south to Riverside
};

// ---------------------------------------------------------------- runtime state
/* down: frames left on the ground after the car hit them. hurt: they get up limping and stay hurt for the rest
 * of the visit, which is the visible injury the owner asked for. */
typedef struct { const Look *lk; float x, z, yaw, hx, hz, walk, speed; int timer; const NpcDef *d; u8 down, hurt, fear; } Npc;   /* fear = panic frames from a gunshot (MS-28) */
static Npc N[16];
Npc *w_npc0 = &N[0];   /* probe hook: first street person (x +4, z +8, down +40) */
static int nn, cur;
static const District *dd;
static int npc_out(const NpcDef *d);   // 0 when a person without a schedule has gone home for the night
static int rain_now(void);
static int tGrass, tRoad, tRoadEW, tWalk, tField, tBoard, btex[NDIST][10];
static void traffic_init(void);
static void traffic_step(float ppx, float ppz);
static void traffic_draw(float camx, float camz, float scy, float ccy);
static void world_fog(int on);
static void world_horizon(void);
static void world_skyline(float camx, float camz, float yawdeg);
static void world_glow(float px, float pz, float camx, float camz, float scy, float ccy);
static void station_pop_draw(u16 *fb);
static void dcard_draw(u16 *fb);
static const char *station_short(void);
static void station_apply(void);
static void ambient_sound(void);
static void robes_init(void);
static void robes_update(float px, float pz);
static void robes_draw(float camx, float camz, float scy, float ccy);
static void run_final_night(void);
static int blocked(float x, float z);
static int in_view(float dx, float dz, float fx, float fz, float rad);
static void walk_pose_simple(Pose *p, float walk, float speed, int run);
static void raw_box(float x0, float y0, float z0, float x1, float y1, float z1, int r, int g, int b);
static void glow_disc(float x, float z, float r, int cr, int cg, int cb, int alpha, int id);
/* Riverside robed watchers: four torch figures by the docks who run when the player gets close. */
typedef struct { float x, z, hx, hz; int run; } Robe;
static Robe robes[4];
static Look robe_look;
static int robes_ready, robes_reset_cur = -1;

/* Building names for the door prompt, the phone map and the sign. A name is always the building's own name. */
static const char *bname(const Bldg *b) { return b->name; }
static const char *bname_map(const Bldg *b)      // the phone map has room for a short label
{
    if (!strcmp(b->name, "STORAGE 1-12")) return "STORAGE";
    if (!strcmp(b->name, "HAUL YARD")) return "HAUL";
    if (!strcmp(b->name, "BAIT AND TACKLE")) return "BAIT";
    if (!strcmp(b->name, "CREEK HOUSE")) return "CREEK";
    if (!strcmp(b->name, "PAWN AND PAWN")) return "PAWN";
    if (!strcmp(b->name, "SILO SHED")) return "SILO";
    if (!strcmp(b->name, "HAY BARN")) return "HAY";
    if (!strcmp(b->name, "GAS AND GARAGE")) return "GAS";
    if (!strcmp(b->name, "MOTEL OFFICE")) return "MOTEL";
    if (!strcmp(b->name, "ROUTE 9 DINER")) return "ROUTE 9";
    if (!strcmp(b->name, "STEVE & REBECCA")) return "TRAILER";
    if (!strcmp(b->name, "CROSSROADS DINER")) return "DINER";
    if (!strcmp(b->name, "BLOCK 7 APARTMENTS")) return "BLOCK 7";
    if (!strcmp(b->name, "CORNER STORE")) return "STORE";
    if (!strcmp(b->name, "BODY SHOP")) return "SHOP";
    if (!strcmp(b->name, "WASH AND DRY")) return "WASH";
    if (!strcmp(b->name, "MAPLE ST HOUSES")) return "HOUSES";
    if (!strcmp(b->name, "THE BLOCKS DINER")) return "DINER";
    if (!strcmp(b->name, "HOUSE 12")) return "HOUSE";
    if (!strcmp(b->name, "WEST END APTS")) return "APTS";
    if (!strcmp(b->name, "BUDGET MART")) return "MART";
    if (!strcmp(b->name, "THE WEST END DINER")) return "DINER";
    if (!strcmp(b->name, "CALDER HOUSES")) return "HOUSES";
    if (!strcmp(b->name, "HOUSE 9")) return "HOUSE";
    if (!strcmp(b->name, "THE WEST END LAUNDRY")) return "LAUNDRY";
    if (!strcmp(b->name, "CHICKEN COOP")) return "COOP";
    if (!strcmp(b->name, "TAPE LAB")) return "LAB";
    if (!strcmp(b->name, "FOUR CORNERS GARAGE")) return "GARAGE";
    if (!strcmp(b->name, "WHITEHAVEN TAPES")) return "TAPES";
    if (!strcmp(b->name, "FOUR CORNERS MART")) return "MARKET";
    if (!strcmp(b->name, "RIVERSIDE WAREHOUSE")) return "WAREHOUSE";
    if (!strcmp(b->name, "RIVER DOCKS")) return "DOCKS";
    if (!strcmp(b->name, "RIVERSIDE FREIGHT")) return "FREIGHT";
    if (!strcmp(b->name, "THE PYRAMID")) return "PYRAMID";
    if (!strcmp(b->name, "SIGIL RECORDS")) return "SIGIL";
    if (!strcmp(b->name, "CRYPT STUDIO")) return "CRYPT";
    if (!strcmp(b->name, "CRYSTAL PALACE")) return "CRYSTAL";
    if (!strcmp(b->name, "THE PALOMINO")) return "PALOMINO";
    if (!strcmp(b->name, "DICE HOUSE")) return "DICE";
    if (!strcmp(b->name, "POKER ROOM")) return "POKER";
    if (!strcmp(b->name, "JUKE JOINT")) return "JUKE";
    if (!strcmp(b->name, "RALEIGH GROCERY")) return "GROCERY";
    if (!strcmp(b->name, "RALEIGH TAPES")) return "TAPES";
    if (!strcmp(b->name, "HYDE PARK TAPES")) return "TAPES";
    if (!strcmp(b->name, "RIVER MARKET")) return "MARKET";
    if (!strcmp(b->name, "CORNER MARKET")) return "MARKET";
    return bname(b);
}
static const void *btex_for(const Bldg *b) { return b->tex; }
/* The district's display lists, and the card shop's while you are inside it. The card shop rebuilds the
 * town on the way out, so the two never need their own memory: one pool, 48 KB saved. */
u32 town_geom_pool[16000];
static const u32 *dl_ground[8], *dl_bldg[10], *dl_props;
static const float QC[4][2] = { { -20, -20 }, { 20, -20 }, { -20, 20 }, { 20, 20 } };
static float gox, goz;
static int gq;

static int load_pal16(const void *bin, int w, int h)
{
    int id;
    glGenTextures(1, &id);
    glBindTexture(0, id);
    glTexImage2D(0, 0, GL_RGB16, w, h, 0, TEXGEN_TEXCOORD, (const u8 *)bin + 32);
    glColorTableEXT(0, 0, 16, 0, 0, (const u16 *)bin);
    return id;
}

static void gquad(float x0, float z0, float x1, float z1, float y, float tpm)
{
    float sx = x1 - x0, sz = z1 - z0;
    int nx = (int)(sx / 20.0f + 0.999f), nz = (int)(sz / 20.0f + 0.999f);
    for (int j = 0; j < nz; j++)
        for (int i = 0; i < nx; i++) {
            float a0 = x0 + sx * i / nx, a1 = x0 + sx * (i + 1) / nx, b0 = z0 + sz * j / nz, b1 = z0 + sz * (j + 1) / nz;
            float cx = (a0 + a1) / 2, cz = (b0 + b1) / 2;
            if (((cx >= 0) + 2 * (cz >= 0)) != gq) continue;
            int u0 = (int)(a0 * tpm) % 1024, v0 = (int)(b0 * tpm) % 1024, u1 = u0 + (int)((a1 - a0) * tpm), v1 = v0 + (int)((b1 - b0) * tpm);
            T(u0, v0); V(a0 - gox, y, b0 - goz); T(u1, v0); V(a1 - gox, y, b0 - goz);
            T(u1, v1); V(a1 - gox, y, b1 - goz); T(u0, v1); V(a0 - gox, y, b1 - goz);
        }
}
// box in the current quadrant's local space (skipped when it belongs to another quadrant)
static void gbox(float x0, float y0, float z0, float x1, float y1, float z1, int r, int g, int b)
{
    float cx = (x0 + x1) / 2, cz = (z0 + z1) / 2;
    if (((cx >= 0) + 2 * (cz >= 0)) != gq) return;
    box(x0 - gox, y0, z0 - goz, x1 - gox, y1, z1 - goz, r, g, b);
}
static void gtree(float x, float z, float s)
{
    gbox(x - 0.15f, 0, z - 0.15f, x + 0.15f, 1.4f * s, z + 0.15f, 96, 66, 40);
    gbox(x - 1.0f * s, 1.2f * s, z - 1.0f * s, x + 1.0f * s, 2.6f * s, z + 1.0f * s, 46, 104, 44);
    gbox(x - 0.7f * s, 2.5f * s, z - 0.7f * s, x + 0.7f * s, 3.4f * s, z + 0.7f * s, 60, 126, 52);
}
/* two modest sodium lamps per district, not a forest of poles: x, z, top height */
static const float LAMP_POS[NDIST][2][3] = {
    { { -5.7f, -4.3f, 3.58f }, { 5.7f, 4.3f, 3.58f } },
    { { -5.8f, -4.0f, 3.50f }, { 5.8f, 14.0f, 3.50f } },
    { { -5.8f, -4.0f, 3.50f }, { 5.8f, 14.0f, 3.50f } },
    { { -10.0f, -4.75f, 3.50f }, { 10.0f, 4.75f, 3.50f } },
    { { -5.8f, -4.8f, 3.60f }, { 0.0f, 0.0f, 0.0f } },      /* Four Corners: one lamp only */
    { { -5.8f, -4.8f, 3.50f }, { 5.8f, 4.8f, 3.50f } },
    { { -5.8f, -6.0f, 3.60f }, { 5.8f, 9.2f, 3.60f } },
};
/* a low striped barrier that says the road ends here - no hidden wall, no loop */
static void gbarrier(float x0, float z0, float x1, float z1)
{
    float lx = x1 - x0, lz = z1 - z0;
    gbox(x0, 0, z0, x1, 1.25f, z1, 38, 36, 44);
    if (lx > lz) {
        for (int i = 0; i < 8; i++) {
            float a = x0 + lx * i / 8.0f, b = x0 + lx * (i + 1) / 8.0f;
            gbox(a, 0.45f, z0 - 0.04f, b, 0.95f, z1 + 0.04f, (i & 1) ? 224 : 212, (i & 1) ? 118 : 206, (i & 1) ? 34 : 184);
        }
    } else {
        for (int i = 0; i < 8; i++) {
            float a = z0 + lz * i / 8.0f, b = z0 + lz * (i + 1) / 8.0f;
            gbox(x0 - 0.04f, 0.45f, a, x1 + 0.04f, 0.95f, b, (i & 1) ? 224 : 212, (i & 1) ? 118 : 206, (i & 1) ? 34 : 184);
        }
    }
    gbox(x0 - 0.15f, 0, z0 - 0.15f, x0 + 0.15f, 1.35f, z0 + 0.15f, 38, 36, 44);
    gbox(x1 - 0.15f, 0, z1 - 0.15f, x1 + 0.15f, 1.35f, z1 + 0.15f, 38, 36, 44);
}

// Grass everywhere except under the given rectangles, so no ground layers overlap (overlapping coplanar
// layers z-fight - the flashing road/grass reported on DraStic). Cells come from the rectangles' own edges.
static void grass_cut(const float (*r)[4], int n, float tpm)
{
    float xs[48], zs[48]; int nx = 0, nz = 0;
    xs[nx++] = -40; xs[nx++] = 40; zs[nz++] = -40; zs[nz++] = 40;
    for (int i = 0; i < n; i++) { xs[nx++] = r[i][0]; xs[nx++] = r[i][2]; zs[nz++] = r[i][1]; zs[nz++] = r[i][3]; }
    for (int i = 0; i < nx; i++) for (int j = i + 1; j < nx; j++) if (xs[j] < xs[i]) { float t = xs[i]; xs[i] = xs[j]; xs[j] = t; }
    for (int i = 0; i < nz; i++) for (int j = i + 1; j < nz; j++) if (zs[j] < zs[i]) { float t = zs[i]; zs[i] = zs[j]; zs[j] = t; }
    for (int a = 0; a + 1 < nx; a++) for (int b = 0; b + 1 < nz; b++) {
        float x0 = xs[a], x1 = xs[a + 1], z0 = zs[b], z1 = zs[b + 1];
        if (x1 - x0 < 0.01f || z1 - z0 < 0.01f || x0 < -40 || x1 > 40 || z0 < -40 || z1 > 40) continue;
        float cx = (x0 + x1) / 2, cz = (z0 + z1) / 2; int covered = 0;
        for (int i = 0; i < n; i++) if (cx > r[i][0] && cx < r[i][2] && cz > r[i][1] && cz < r[i][3]) { covered = 1; break; }
        if (!covered) gquad(x0, z0, x1, z1, 0, tpm);
    }
}

// Texture VRAM is tight (every wrestler face is 16 KB): the town keeps only the current district's storefronts,
// and gives everything back while you're inside Holo Hits and when you leave town.
static void world_tex_load(void)
{
    if (tGrass) return;
    tGrass = load_tex(w_grass_bin, 64, 64, 1); tRoad = load_tex(w_road_bin, 64, 64, 1); tRoadEW = load_tex(w_road_ew_bin, 64, 64, 1);
    tWalk = load_tex(w_walk_bin, 64, 64, 1); tField = load_tex(w_field_bin, 64, 64, 1);
    tBoard = load_pal16(bo_kblk_bin, 128, 64);                       /* the K-BLK 97.1 street billboard */
}
static void del_tex(int *t) { if (*t) { glDeleteTextures(1, t); *t = 0; } }
static void world_tex_free(int keep_district)
{
    for (int d = 0; d < NDIST; d++) if (d != keep_district) for (int i = 0; i < 10; i++) del_tex(&btex[d][i]);
    if (keep_district < 0) { del_tex(&tGrass); del_tex(&tRoad); del_tex(&tRoadEW); del_tex(&tWalk); del_tex(&tField); del_tex(&tBoard); }
}

static void build_district(void)
{
    world_tex_free(cur);
    world_tex_load();
    rec_pool(town_geom_pool, REC_WORDS(town_geom_pool));
    for (gq = 0; gq < 4; gq++) {
        gox = QC[gq][0]; goz = QC[gq][1];
        rec_begin();
        poly(31, 0);
        int g = dd->ground;
        static const float CUT0[15][4] = { { -40, -7, 40, -4 }, { -40, 4, 40, 7 }, { -7, -40, -4, -7 }, { 4, -40, 7, -7 }, { -7, 7, -4, 40 }, { 4, 7, 7, 40 },
                                           { -24, 7, -7, 12 }, { 22, 7, 38, 12 }, { -40, -4, 40, 4 }, { -4, -40, 4, -4 }, { -4, 4, 4, 40 },
                                           { -18, -10, -14, -7 }, { 14, -10, 18, -7 }, { 30.5f, -10, 34.5f, -7 }, { -34, 7, -30, 12 } };
        static const float CUTX[2][4] = { { -7, -40, 7, 40 }, { -40, 2, 40, 12 } };        /* Frayser / Raleigh: main street + cross street */
        static const float CUTHY[2][4] = { { -40, -7, 40, 7 }, { -40, -40, 40, -28 } };      /* Hyde Park: river road + water */
        static const float CUT1[4][4] = { { -40, -12, 40, -9 }, { -40, 14, 40, 22 }, { -40, -9, 40, 10 }, { -1, 10.4f, 5, 13.6f } };
        static const float CUT2[6][4] = { { -38, 4, -10, 36 }, { 10, 12, 24, 36 }, { -3, -12, 3, 40 }, { 26, 16, 39, 38 }, { -8, 12, -4, 16 }, { -40, -40, -39.99f, -39.99f } };
        static const float CUT3[1][4] = { { -3.5f, -40, 3.5f, 40 } };
        static const float CUTV[1][4] = { { -4.2f, -40, 4.2f, 40 } };      /* second place: the road runs north-south */
        static const float CUTH[1][4] = { { -40, -4.2f, 40, 4.2f } };      /* second place: the road runs east-west */
        static const float CUTWC[12][4] = { { -40, -7, 40, -4 }, { -40, 4, 40, 7 }, { -7, -40, -4, -7 }, { 4, -40, 7, -7 }, { -7, 7, -4, 40 }, { 4, 7, 7, 40 },
                                           { -40, -4, 40, 4 }, { -4, -40, 4, -4 }, { -4, 4, 4, 40 }, { -38, -12, -7, -7 }, { 7, -12, 32, -7 }, { -38, 7, -7, 12 } };
        static const float CUTRV[12][4] = { { -40, -7, 40, -4 }, { -40, 4, 40, 7 }, { -7, -40, -4, -7 }, { 4, -40, 7, -7 }, { -7, 7, -4, 40 }, { 4, 7, 7, 40 },
                                           { -40, -4, 40, 4 }, { -4, -40, 4, -4 }, { -4, 4, 4, 40 }, { -38, -14, -7, -7 }, { 7, -14, 36, -7 }, { 7, 7, 34, 14 } };
        static const float CUTPY[5][4] = { { -34, -14, -7, 14 }, { -7, -14, -4, 40 }, { -4, -14, 4, 40 }, { 4, -14, 7, 40 }, { 7, -14, 34, 14 } };
        BIND(tGrass); BEGIN(GL_QUADS); C(170, 180, 146);   /* MS-15: dead night grass, not bright turf */
        if (g == 0) grass_cut(CUT0, 15, 8); else if (g == 1) grass_cut(CUT1, 4, 8); else if (g == 2) grass_cut(CUT2, 5, 8);
        else if (g == 3) grass_cut(CUT3, 1, 8); else if (g == 4) grass_cut(ROAD[cur].axis ? CUTH : CUTV, 1, 8);
        else if (cur == 3) grass_cut(CUTHY, 2, 8);
        else if (cur == 4) grass_cut(CUTWC, 12, 8);
        else if (cur == 5) grass_cut(CUTRV, 12, 8);
        else if (cur == 6) grass_cut(CUTPY, 5, 8);
        else grass_cut(CUTX, 2, 8);
        END();
        if (g == 0) {
            BIND(tWalk); BEGIN(GL_QUADS); C(255, 255, 255);
            gquad(-40, -7, 40, -4, 0, 12); gquad(-40, 4, 40, 7, 0, 12); gquad(-7, -40, -4, -7, 0, 12); gquad(4, -40, 7, -7, 0, 12);
            gquad(-7, 7, -4, 40, 0, 12); gquad(4, 7, 7, 40, 0, 12); gquad(-24, 7, -7, 12, 0, 12); gquad(22, 7, 38, 12, 0, 12);
            gquad(-18, -10, -14, -7, 0, 12); gquad(14, -10, 18, -7, 0, 12); gquad(30.5f, -10, 34.5f, -7, 0, 12); gquad(-34, 7, -30, 12, 0, 12); END();
            C(226, 228, 244);
            BIND(tRoadEW); BEGIN(GL_QUADS); gquad(-40, -4, 40, 4, 0, 8); END();
            BIND(tRoad); BEGIN(GL_QUADS); gquad(-4, -40, 4, -4, 0, 8); gquad(-4, 4, 4, 40, 0, 8); END();
            BIND(0);
            /* lane dashes and the crosswalks at Jackson and Watkins */
            for (int i = -9; i <= 9; i++) if (i < -1 || i > 1) {
                gbox(i * 4.0f, 0.02f, -0.07f, i * 4.0f + 1.7f, 0.035f, 0.07f, 196, 162, 62);
                gbox(-0.07f, 0.02f, i * 4.0f, 0.07f, 0.035f, i * 4.0f + 1.7f, 196, 162, 62);
            }
            for (int i = 0; i < 4; i++) {
                float cz = 5.5f + i * 0.9f;
                gbox(-3.6f, 0.02f, cz, 3.6f, 0.045f, cz + 0.42f, 210, 210, 218);
                gbox(-3.6f, 0.02f, -cz - 0.42f, 3.6f, 0.045f, -cz, 210, 210, 218);
            }
            /* two slim sodium lamps on the corners, not a row of poles */
            for (int li = 0; li < 2; li++) {
                float lx = LAMP_POS[cur][li][0], lz = LAMP_POS[cur][li][1], lh = LAMP_POS[cur][li][2];
                gbox(lx - 0.07f, 0, lz - 0.07f, lx + 0.07f, lh - 0.20f, lz + 0.07f, 46, 44, 52);
                gbox(lx - 0.20f, lh - 0.28f, lz - 0.20f, lx + 0.20f, lh - 0.04f, lz + 0.20f, 64, 56, 50);
                gbox(lx - 0.12f, lh - 0.34f, lz - 0.12f, lx + 0.12f, lh - 0.26f, lz + 0.12f, 206, 172, 108);
            }
            /* the sidewalk is a real path to every door: two trees, a queue post at the Palace, a payphone */
            gtree(-36, -8.5f, 1.0f); gtree(22, 26.5f, 0.9f);
            gbox(-19.6f, 0, -8.55f, -19.3f, 1.0f, -8.25f, 88, 66, 42); gbox(-19.65f, 1.0f, -8.6f, -19.25f, 1.22f, -8.2f, 255, 84, 190);
            gbox(-12.7f, 0, -8.55f, -12.4f, 1.0f, -8.25f, 88, 66, 42); gbox(-12.75f, 1.0f, -8.6f, -12.35f, 1.22f, -8.2f, 255, 84, 190);
            gbox(8.0f, 0, 11.0f, 10.6f, 1.6f, 13.2f, 34, 54, 40); gbox(7.7f, 1.6f, 10.8f, 10.9f, 1.75f, 13.4f, 26, 38, 32);             // dumpster, lid half open
            gbox(12.4f, 0, 11.0f, 12.8f, 0.7f, 11.4f, 26, 34, 28); gbox(12.1f, 0, 12.0f, 12.9f, 0.9f, 12.8f, 24, 30, 26);             // trash bags by the dumpster
            gbox(20, 0, -6, 22, 0.9f, -4.8f, 24, 24, 30); gbox(20.2f, 0.9f, -5.8f, 21.8f, 1.15f, -5.0f, 18, 18, 24);                   // cracked payphone
            gbox(-33, 0, 5.6f, -32.2f, 0.9f, 6.2f, 28, 38, 30);                                                                         // trash bags
            gbox(10.4f, 0, -6.2f, 11.0f, 0.50f, -5.6f, 96, 74, 48); gbox(10.46f, 0.50f, -6.14f, 10.94f, 0.55f, -5.66f, 40, 34, 28);   // milk crate, the dice table
            gbox(11.6f, 0, -6.3f, 12.6f, 0.40f, -5.8f, 30, 30, 36); gbox(11.9f, 0.40f, -6.32f, 12.5f, 0.60f, -6.06f, 176, 44, 44);     // boombox on the kerb
            gtree(-34, 30, 0.9f); gtree(36, 30, 1.0f);
            gbarrier(36.25f, -4.0f, 36.55f, 4.0f);                 // east road closed: no loop, no fake exit
        } else if (g == 1) {
            BIND(tWalk); BEGIN(GL_QUADS); C(255, 255, 255); gquad(-40, -12, 40, -9, 0, 12); END();
            BIND(tRoadEW); BEGIN(GL_QUADS); gquad(-40, 14, 40, 22, 0, 8); END();
            BIND(0);
            gbox(-40, 0, -9, -20.01f, 0.02f, 10, 50, 50, 56); gbox(-19.99f, 0, -9, -0.01f, 0.02f, 10, 50, 50, 56);
            gbox(0.01f, 0, -9, 19.99f, 0.02f, 10, 50, 50, 56); gbox(20.01f, 0, -9, 40, 0.02f, 10, 50, 50, 56);                      // the lot
            for (int i = 0; i < 14; i++) { float x = -36 + i * 5.4f; gbox(x, 0.02f, -7, x + 0.15f, 0.09f, -2, 230, 230, 230); gbox(x, 0.02f, 2, x + 0.15f, 0.09f, 7, 230, 230, 230); }
            gbox(-1, 0, 10.4f, 5, 0.04f, 13.6f, 70, 70, 78); gbox(1.6f, 0.04f, 11.6f, 2.4f, 0.12f, 12.4f, 230, 60, 60);              // drive-thru lane and bell strip
            gbox(-3, 0, 10.2f, -2.8f, 2.6f, 10.4f, 90, 90, 100); gbox(-4.2f, 2.0f, 10.1f, -1.6f, 2.8f, 10.5f, 30, 80, 170);         // DONATIONS sign
            gbox(-37, 0, 7.4f, -35, 2.4f, 7.6f, 60, 110, 200); gbox(-37.2f, 2.4f, 7.2f, -34.8f, 2.5f, 8.6f, 60, 110, 200);          // bus shelter
            for (int i = 0; i < 4; i++) { float x = -30 + i * 20.0f; gbox(x - 0.1f, 0, 0, x + 0.1f, 6, 0.2f, 90, 90, 100); gbox(x - 0.8f, 6, -0.2f, x + 0.8f, 6.2f, 0.4f, 255, 240, 200); }
            gbox(9, 0, 6, 10.8f, 1.4f, 9.6f, 60, 140, 80); gbox(-22, 0, -3, -20.4f, 1.0f, -1.8f, 200, 200, 210);                    // cart return, stray cart
        } else if (g == 2) {
            BIND(tField); BEGIN(GL_QUADS); C(255, 255, 255); gquad(-38, 4, -10, 36, 0, 8); gquad(10, 12, 24, 36, 0, 8); END();
            BIND(tRoad); BEGIN(GL_QUADS); C(176, 178, 198); gquad(-3, -12, 3, 40, 0, 8); END();
            BIND(0);
            /* lane dashes, the lot edge lamps and a parked car out on Austin Peay */
            for (int i = -2; i <= 9; i++) gbox(-0.07f, 0.02f, i * 4.0f, 0.07f, 0.035f, i * 4.0f + 1.7f, 196, 162, 62);
            for (int i = 0; i < 5; i++) {
                float lz = -28.0f + i * 14.0f;
                gbox(-5.22f, 0, lz - 0.08f, -5.06f, 4.5f, lz + 0.08f, 44, 44, 54); gbox(-5.5f, 4.5f, lz - 0.22f, -4.74f, 4.66f, lz + 0.22f, 150, 120, 70);
                gbox(5.06f, 0, lz - 0.08f, 5.22f, 4.5f, lz + 0.08f, 44, 44, 54);  gbox(4.74f, 4.5f, lz - 0.22f, 5.5f, 4.66f, lz + 0.22f, 150, 120, 70);
            }
            gbox(-6.8f, 0.18f, 16.0f, -5.0f, 0.84f, 20.0f, 84, 58, 34); gbox(-6.5f, 0.84f, 16.8f, -5.3f, 1.36f, 19.2f, 58, 40, 24);
            gbox(26, 0, 16, 39, 0.03f, 38, 60, 120, 200);                                                                           // the lake
            gbox(30 - 0.25f, 0, 2, 30 + 0.25f, 7, 2.5f, 150, 150, 160);                                                             // windmill tower
            gbox(27.2f, 6.6f, 2.6f, 32.8f, 7.0f, 2.7f, 240, 240, 240); gbox(29.8f, 4.2f, 2.6f, 30.2f, 9.8f, 2.7f, 240, 240, 240);
            gbox(4, 0, -16, 8, 0.9f, -13.4f, 150, 110, 70); gbox(4.2f, 0.9f, -15.8f, 7.8f, 1.0f, -13.6f, 230, 210, 150);            // guinea pig hutch
            gbox(4.8f, 1.0f, -15, 5.2f, 1.2f, -14.6f, 250, 250, 250); gbox(6.2f, 1.0f, -14.8f, 6.6f, 1.2f, -14.4f, 200, 140, 80);
            for (int i = 0; i < 9; i++) gbox(-10 + i * 2.5f, 0, 1.6f, -9.9f + i * 2.5f, 1.0f, 1.7f, 120, 90, 56);
            gbox(-10, 0.6f, 1.62f, 10, 0.7f, 1.68f, 120, 90, 56);
            gtree(-34, -8, 1.3f); gtree(34, -8, 1.2f); gtree(-36, -34, 1.4f); gtree(36, -32, 1.1f); gtree(20, 6, 1.0f);
            gbox(-2, 0, 30, 2, 1.3f, 31.8f, 170, 40, 40); gbox(-1.2f, 1.3f, 30.2f, 0.4f, 2.0f, 31.6f, 150, 30, 30);                 // the truck
            gbox(-8, 0, 12, -4, 0.03f, 16, 150, 110, 64);                                                                           // the brawling spot
        } else if (g == 3) {
            /* ---- The South Farm: the lane, the garden, the hen yard and the trailer skirt ---- */
            BIND(tRoad); BEGIN(GL_QUADS); C(214, 184, 136); gquad(-3, -40, 3, 40, 0, 8); END();
            BIND(0);
            gbox(-2.7f, 0, -32.4f, -2.3f, 2.4f, -32.0f, 130, 96, 58); gbox(2.3f, 0, -32.4f, 2.7f, 2.4f, -32.0f, 130, 96, 58);
            gbox(-2.8f, 2.2f, -32.4f, 2.8f, 2.5f, -32.0f, 150, 112, 66);
            for (int i = 0; i < 7; i++) gbox(-1.9f + i * 0.62f, 0.35f, -32.3f, -1.7f + i * 0.62f, 2.2f, -32.1f, 160, 120, 70);        // gate bars
            gbox(-14.2f, 0, 17.4f, -3.2f, 0.5f, 19.6f, 150, 110, 64);                                                                 // garden beds
            gbox(-11.4f, 0, 17.4f, -10.2f, 0.5f, 19.6f, 150, 110, 64);
            gbox(-7.4f, 0, 17.4f, -6.2f, 0.5f, 19.6f, 150, 110, 64);
            for (int b = 0; b < 3; b++) for (int i = 0; i < 5; i++) {
                float x = -14.0f + b * 4.0f + (i % 3) * 0.9f, z = 17.7f + (i / 3) * 0.9f;
                gbox(x, 0.45f, z, x + 0.28f, 0.62f, z + 0.28f, 60, 150, 62);                                                         // tomato and pepper plants
            }
            gbox(-1.6f, 0, 15.6f, 1.6f, 0.5f, 16.4f, 120, 92, 60); gbox(-1.0f, 0.5f, 15.8f, -0.6f, 0.7f, 16.2f, 240, 220, 60);       // the sunflower
            gbox(-0.4f, 0.5f, 15.8f, 0.4f, 0.75f, 16.2f, 250, 200, 40);
            for (int i = 0; i <= 8; i++) {                                                                                             // white hen fence
                float z = 1.5f + i * 2.0f;
                gbox(5.6f, 0, z - 0.06f, 5.72f, 1.1f, z + 0.06f, 236, 236, 230); gbox(21.2f, 0, z - 0.06f, 21.32f, 1.1f, z + 0.06f, 236, 236, 230);
                if (i < 8) { gbox(5.6f, 0.75f, z, 5.72f, 0.87f, z + 2, 240, 240, 234); gbox(21.2f, 0.75f, z, 21.32f, 0.87f, z + 2, 240, 240, 234); }
            }
            for (int i = 0; i <= 8; i++) gbox(5.6f + i * 2.0f, 0.75f, 1.5f, 7.6f + i * 2.0f, 0.87f, 1.62f, 240, 240, 234);
            gbox(5.6f, 0.75f, 17.0f, 21.3f, 0.87f, 17.12f, 236, 236, 230);
            for (int i = 0; i < 7; i++) {                                                                                              // the hens
                float x = 8.0f + (i * 37) % 11, z = 4.0f + (i * 53) % 11;
                gbox(x, 0.02f, z, x + 0.34f, 0.4f, z + 0.5f, 248, 248, 244);
                gbox(x + 0.28f, 0.34f, z + 0.34f, x + 0.42f, 0.5f, z + 0.48f, 250, 250, 246);
                gbox(x + 0.30f, 0.5f, z + 0.36f, x + 0.40f, 0.56f, z + 0.46f, 214, 46, 40);
                gbox(x + 0.42f, 0.38f, z + 0.38f, x + 0.5f, 0.44f, z + 0.44f, 240, 190, 60);
            }
            gbox(-14.0f, 0, -11.8f, -3.0f, 0.18f, -11.4f, 240, 240, 236);                                                               // trailer step
            gbox(-2.2f, 0, -22.2f, -1.9f, 1.0f, -21.9f, 96, 70, 50); gbox(-15.1f, 0, -22.2f, -14.8f, 1.0f, -21.9f, 96, 70, 50);
            gbox(9.6f, 0, -14.6f, 20.4f, 0.2f, -14.2f, 150, 110, 64);                                                                  // coop ramp
            gbox(23, 0, 4, 24, 1.2f, 5, 120, 92, 60); gbox(23.05f, 0.5f, 4.05f, 23.95f, 1.1f, 4.95f, 60, 70, 140);                    // feed bin
            gtree(-32, -14, 1.2f); gtree(32, -16, 1.3f); gtree(-33, 24, 1.1f); gtree(30, 30, 1.2f);
        } else if (g == 4) {
            /* ---- a back road out of the town: the same road surface, grass, trees and this place's own props ---- */
            if (ROAD[cur].axis) {
                BIND(tRoadEW); BEGIN(GL_QUADS); C(214, 184, 136); gquad(-40, -4, 40, 4, 0, 8); END();
                BIND(0);
                for (int i = -6; i <= 6; i++) { gbox(i * 5.4f - 0.08f, 0.02f, -5.0f, i * 5.4f + 0.08f, 0.5f, -4.85f, 120, 96, 62); }
                for (int i = 0; i < 5; i++) { gtree(-30 + i * 15.0f, -14 - (i % 2) * 6, 1.1f); gtree(-24 + i * 13.0f, 16 + (i % 3) * 5, 1.0f); }
            } else {
                BIND(tRoad); BEGIN(GL_QUADS); C(214, 184, 136); gquad(-4, -40, 4, 40, 0, 8); END();
                BIND(0);
                for (int i = -6; i <= 6; i++) { gbox(-5.0f, 0.02f, i * 5.4f - 0.08f, -4.85f, 0.5f, i * 5.4f + 0.08f, 120, 96, 62); }
                for (int i = 0; i < 5; i++) { gtree(-14 - (i % 2) * 6, -30 + i * 15.0f, 1.1f); gtree(16 + (i % 3) * 5, -24 + i * 13.0f, 1.0f); }
            }
            if (cur == 4) {                                                        // ROUTE 9: diner sign, pumps, a big rig
                gbox(-8.0f, 0, 6.0f, -7.6f, 5.0f, 6.4f, 96, 96, 104); gbox(-9.4f, 4.6f, 6.1f, -6.2f, 6.2f, 6.3f, 250, 210, 70);
                gbox(8.0f, 0, 4.0f, 10.4f, 0.18f, 9.0f, 200, 200, 206); gbox(8.4f, 0.18f, 4.6f, 9.0f, 1.9f, 5.2f, 210, 60, 50);
                gbox(9.4f, 0.18f, 4.6f, 10.0f, 1.9f, 5.2f, 210, 60, 50); gbox(8.4f, 1.9f, 4.6f, 10.0f, 2.1f, 5.2f, 230, 230, 220);
                gbox(14.0f, 0, 20.0f, 18.4f, 3.2f, 23.0f, 160, 40, 36); gbox(18.4f, 0, 20.2f, 30.0f, 3.4f, 22.8f, 220, 214, 198);
                gbox(17.9f, 0.6f, 20.6f, 18.5f, 2.6f, 22.4f, 90, 140, 170);
            } else if (cur == 5) {                                                 // STORAGE: a row of unit doors and a fence
                for (int i = 0; i < 6; i++) { float x = -34 + i * 3.6f; gbox(x, 0, -12.0f, x + 3.2f, 3.0f, -11.6f, 178, 178, 182); gbox(x + 0.2f, 0, -11.6f, x + 3.0f, 2.6f, -11.4f, 120, 124, 130); }
                for (int i = 0; i < 12; i++) { float z = -34 + i * 6.0f; gbox(-38.0f, 0, z, -37.7f, 1.6f, z + 0.3f, 150, 150, 156); }
                gbox(-37.9f, 1.3f, -34.0f, -37.6f, 1.5f, 32.0f, 160, 160, 166); gbox(6.0f, 0, 8.0f, 9.0f, 1.6f, 11.0f, 150, 120, 60);
                gbox(6.4f, 1.6f, 8.4f, 8.6f, 2.8f, 10.6f, 90, 120, 90);
            } else if (cur == 6) {                                                 // CREEK BRIDGE: a covered bridge over the water
                gbox(-6.0f, 0, -12.0f, 6.0f, 3.4f, -4.0f, 130, 96, 58);            // the bridge deck and shed sides
                gbox(-6.2f, 3.4f, -12.0f, 6.2f, 3.8f, -4.0f, 96, 66, 44);          // roof
                gbox(-3.6f, 0, -11.6f, 3.6f, 0.02f, -4.4f, 60, 110, 150);          // the creek under it
                gbox(-6.2f, 0, -4.2f, -5.8f, 1.6f, -3.8f, 150, 150, 156); gbox(5.8f, 0, -4.2f, 6.2f, 1.6f, -3.8f, 150, 150, 156);
                gbox(-30.0f, 0, 14.0f, -29.6f, 3.2f, 14.4f, 96, 70, 50); gbox(-30.4f, 3.0f, 13.6f, -29.2f, 4.0f, 14.8f, 210, 60, 50);
            } else if (cur == 9 || cur == 10) {                                     // THE BLOCKS and WEST END: a quiet street of houses
                for (int i = -4; i <= 4; i++) { float x = i * 8.0f; gbox(x - 0.09f, 0, -5.2f, x + 0.09f, 3.2f, -5.0f, 90, 90, 100);
                    gbox(x - 0.5f, 3.2f, -5.4f, x + 0.5f, 3.35f, -4.8f, 250, 240, 200);
                    gbox(x - 0.09f, 0, 5.2f, x + 0.09f, 3.2f, 5.4f, 90, 90, 100); gbox(x - 0.5f, 3.2f, 4.8f, x + 0.5f, 3.35f, 5.4f, 250, 240, 200); }
                gbox(-3.0f, 0, -5.6f, -2.4f, 0.7f, -5.0f, 200, 60, 50);                    // hydrant
                gbox(6.0f, 0, 6.4f, 9.0f, 1.9f, 8.6f, 60, 90, 160); gbox(6.3f, 1.2f, 6.6f, 8.7f, 1.7f, 8.4f, 120, 170, 200);   // a parked car
                for (int i = 0; i < 4; i++) { gbox(-28 + i * 18.0f, 0, 7.6f, -27.7f, 1.4f, 7.9f, 150, 150, 156); }
            } else {                                                               // FAR FIELD: hay, a silo, a water trough
                for (int i = 0; i < 7; i++) gbox(-26.0f + i * 7.0f, 0, 14.0f, -24.0f + i * 7.0f, 1.3f, 16.0f, 200, 176, 96);
                gbox(24.0f, 0, -6.0f, 30.0f, 7.0f, 0.0f, 190, 190, 196); gbox(23.8f, 7.0f, -6.2f, 30.2f, 7.6f, 0.2f, 150, 150, 156);
                gbox(-12.0f, 0, 6.0f, -8.0f, 0.7f, 8.0f, 120, 120, 126); gbox(-11.6f, 0.2f, 6.4f, -8.4f, 0.6f, 7.6f, 60, 110, 150);
                gbox(-24.0f, 0, -6.0f, -23.6f, 4.6f, -5.6f, 96, 70, 50);
            }
        } else if (cur == 3) {
            /* ---- HYDE PARK: one river road east-west, shops facing it, Wolf River behind a rail ---- */
            BIND(tWalk); BEGIN(GL_QUADS); C(255, 255, 255);
            gquad(-40, -7, 40, -4, 0, 12); gquad(-40, 4, 40, 7, 0, 12); END();
            C(226, 228, 244);
            BIND(tRoadEW); BEGIN(GL_QUADS); gquad(-40, -4, 40, 4, 0, 8); END();
            BIND(0);
            /* the river and its ripples, then a wooden rail along the bank */
            gbox(-40, 0, -40, 40, 0.02f, -28, 18, 44, 68);
            for (int i = 0; i < 7; i++) { float z = -35.0f + i * 1.0f; gbox(-37.0f + i * 2.0f, 0.021f, z, -23.0f + i * 3.0f, 0.03f, z + 0.16f, 54, 96, 116); }
            for (int i = -7; i <= 7; i++) {
                float x = i * 5.0f;
                gbox(x - 0.10f, 0, -28.4f, x + 0.10f, 1.15f, -28.2f, 48, 42, 38);
                if (i < 7) {
                    gbox(x, 0.9f, -28.35f, x + 5.0f, 1.04f, -28.25f, 88, 72, 54);
                    gbox(x, 0.45f, -28.35f, x + 5.0f, 0.57f, -28.25f, 74, 60, 46);
                }
            }
            for (int i = -9; i <= 9; i++) if (i) gbox(i * 4.0f, 0.02f, -0.07f, i * 4.0f + 1.7f, 0.035f, 0.07f, 196, 162, 62);
            for (int i = 0; i < 2; i++) {
                float lx = LAMP_POS[cur][i][0], lz = LAMP_POS[cur][i][1], lh = LAMP_POS[cur][i][2];
                gbox(lx - 0.07f, 0, lz - 0.07f, lx + 0.07f, lh - 0.20f, lz + 0.07f, 46, 44, 52);
                gbox(lx - 0.20f, lh - 0.30f, lz - 0.20f, lx + 0.20f, lh - 0.06f, lz + 0.20f, 64, 56, 50);
                gbox(lx - 0.12f, lh - 0.36f, lz - 0.12f, lx + 0.12f, lh - 0.28f, lz + 0.12f, 206, 172, 108);
            }
            /* gold door posts at the POKER ROOM, teal posts at the RIVER MARKET */
            gbox(-26.6f, 0, 7.0f, -26.3f, 1.25f, 7.3f, 88, 20, 24); gbox(-26.65f, 1.25f, 6.95f, -26.25f, 1.5f, 7.35f, 255, 196, 96);
            gbox(-19.7f, 0, 7.0f, -19.4f, 1.25f, 7.3f, 88, 20, 24); gbox(-19.75f, 1.25f, 6.95f, -19.35f, 1.5f, 7.35f, 255, 196, 96);
            gbox(17.3f, 0, 7.0f, 17.6f, 1.25f, 7.3f, 20, 54, 58); gbox(17.25f, 1.25f, 6.95f, 17.65f, 1.5f, 7.35f, 130, 204, 236);
            gbox(24.4f, 0, 7.0f, 24.7f, 1.25f, 7.3f, 20, 54, 58); gbox(24.35f, 1.25f, 6.95f, 24.75f, 1.5f, 7.35f, 130, 204, 236);
            gbox(0.0f, 0, -6.55f, 2.6f, 0.42f, -5.95f, 72, 60, 46); gbox(0.0f, 0.42f, -6.5f, 0.3f, 0.92f, -6.0f, 72, 60, 46); gbox(2.3f, 0.42f, -6.5f, 2.6f, 0.92f, -6.0f, 72, 60, 46);
            gbox(8.4f, 0, 5.8f, 9.4f, 0.9f, 6.3f, 24, 24, 30); gbox(8.55f, 0.9f, 5.9f, 9.25f, 1.15f, 6.2f, 18, 18, 24);
            gbox(33.6f, 0, 10.2f, 35.8f, 1.5f, 12.2f, 34, 54, 40);
            gtree(-38, 24, 1.0f); gtree(38, 27, 0.9f); gtree(-38, -13, 1.0f); gtree(38, -14, 0.9f);
            /* the west road now opens toward Riverside: no barrier, just the lane dashes and a road sign */
            gbox(-36.8f, 0, 7.4f, -36.5f, 2.3f, 7.7f, 70, 66, 60); gbox(-37.4f, 2.1f, 7.35f, -35.9f, 2.85f, 7.7f, 230, 208, 140);
        } else if (cur == 4) {
            /* ---- WHITEHAVEN - FOUR CORNERS: a true four-way crossroads with chalk and one lamp ---- */
            BIND(tWalk); BEGIN(GL_QUADS); C(255, 255, 255);
            gquad(-40, -7, 40, -4, 0, 12); gquad(-40, 4, 40, 7, 0, 12);
            gquad(-7, -40, -4, -7, 0, 12); gquad(4, -40, 7, -7, 0, 12);
            gquad(-7, 7, -4, 40, 0, 12); gquad(4, 7, 7, 40, 0, 12);
            gquad(-38, -12, -7, -7, 0, 12); gquad(7, -12, 32, -7, 0, 12); gquad(-38, 7, -7, 12, 0, 12); END();
            C(226, 228, 244);
            BIND(tRoadEW); BEGIN(GL_QUADS); gquad(-40, -4, 40, 4, 0, 8); END();
            BIND(tRoad); BEGIN(GL_QUADS); gquad(-4, -40, 4, -4, 0, 8); gquad(-4, 4, 4, 40, 0, 8); END();
            BIND(0);
            for (int i = -9; i <= 9; i++) if (i < -1 || i > 1) {
                gbox(i * 4.0f, 0.02f, -0.07f, i * 4.0f + 1.7f, 0.035f, 0.07f, 196, 162, 62);
                gbox(-0.07f, 0.02f, i * 4.0f, 0.07f, 0.035f, i * 4.0f + 1.7f, 196, 162, 62);
            }
            /* the chalk cross and the four corner marks: the only ritual in Whitehaven */
            gbox(-2.4f, 0.03f, -0.10f, 2.4f, 0.06f, 0.10f, 214, 206, 180);
            gbox(-0.10f, 0.03f, -2.4f, 0.10f, 0.06f, 2.4f, 214, 206, 180);
            for (int i = 0; i < 4; i++) {
                float cx = (i & 1) ? 2.8f : -2.8f, cz = (i & 2) ? 2.8f : -2.8f;
                gbox(cx - 0.42f, 0.03f, cz - 0.07f, cx + 0.42f, 0.055f, cz + 0.07f, 206, 198, 172);
                gbox(cx - 0.07f, 0.03f, cz - 0.42f, cx + 0.07f, 0.055f, cz + 0.42f, 206, 198, 172);
            }
            /* one sodium lamp over the crossing */
            { float lx = LAMP_POS[cur][0][0], lz = LAMP_POS[cur][0][1], lh = LAMP_POS[cur][0][2];
              gbox(lx - 0.07f, 0, lz - 0.07f, lx + 0.07f, lh - 0.20f, lz + 0.07f, 46, 44, 52);
              gbox(lx - 0.20f, lh - 0.28f, lz - 0.20f, lx + 0.20f, lh - 0.04f, lz + 0.20f, 64, 56, 50);
              gbox(lx - 0.12f, lh - 0.34f, lz - 0.12f, lx + 0.12f, lh - 0.26f, lz + 0.12f, 206, 172, 108); }
            /* corner post on the south-east corner */
            gbox(7.3f, 0, -7.3f, 7.5f, 2.2f, -7.1f, 80, 76, 68); gbox(6.6f, 2.0f, -7.35f, 8.2f, 2.85f, -7.05f, 232, 208, 136);
            gbox(6.85f, 2.22f, -7.4f, 7.95f, 2.58f, -7.0f, 46, 34, 26);
            /* door posts: garage amber, tapes purple, mart red */
            gbox(-25.5f, 0, -12.0f, -25.2f, 1.35f, -11.7f, 88, 54, 24); gbox(-25.55f, 1.35f, -12.05f, -25.15f, 1.6f, -11.65f, 255, 210, 110);
            gbox(-22.5f, 0, -12.0f, -22.2f, 1.35f, -11.7f, 88, 54, 24); gbox(-22.55f, 1.35f, -12.05f, -22.15f, 1.6f, -11.65f, 255, 210, 110);
            gbox(21.3f, 0, -12.0f, 21.6f, 1.35f, -11.7f, 32, 24, 50); gbox(21.25f, 1.35f, -12.05f, 21.65f, 1.6f, -11.65f, 196, 128, 236);
            gbox(22.4f, 0, -12.0f, 22.7f, 1.35f, -11.7f, 32, 24, 50); gbox(22.35f, 1.35f, -12.05f, 22.75f, 1.6f, -11.65f, 196, 128, 236);
            gbox(-26.5f, 0, 12.0f, -26.2f, 1.35f, 12.3f, 80, 24, 22); gbox(-26.55f, 1.35f, 11.95f, -26.15f, 1.6f, 12.35f, 255, 130, 100);
            gbox(-23.5f, 0, 12.0f, -23.2f, 1.35f, 12.3f, 80, 24, 22); gbox(-23.55f, 1.35f, 11.95f, -23.15f, 1.6f, 12.35f, 255, 130, 100);
            /* a bench, a payphone, a tree and a dumpster keep the corner lived-in */
            gbox(8.6f, 0, 9.0f, 11.2f, 0.42f, 9.6f, 72, 60, 46); gbox(8.6f, 0.42f, 9.05f, 8.9f, 0.92f, 9.55f, 72, 60, 46); gbox(10.9f, 0.42f, 9.05f, 11.2f, 0.92f, 9.55f, 72, 60, 46);
            gbox(8.4f, 0, -8.8f, 9.4f, 0.9f, -8.3f, 24, 24, 30); gbox(8.55f, 0.9f, -8.7f, 9.25f, 1.15f, -8.4f, 18, 18, 24);
            gtree(-31, -9.5f, 1.0f); gtree(33, 31, 0.9f);
            gbarrier(-4.0f, 36.25f, 4.0f, 36.55f); gbarrier(36.25f, -4.0f, 36.55f, 4.0f); gbarrier(-36.55f, -4.0f, -36.25f, 4.0f);
        } else if (cur == 5) {
            /* ---- RIVERSIDE WAREHOUSES: brick docks, cross wall, robed watchers and the final warehouse ---- */
            BIND(tWalk); BEGIN(GL_QUADS); C(255, 255, 255);
            gquad(-40, -7, 40, -4, 0, 12); gquad(-40, 4, 40, 7, 0, 12);
            gquad(-7, -40, -4, -7, 0, 12); gquad(4, -40, 7, -7, 0, 12);
            gquad(-7, 7, -4, 40, 0, 12); gquad(4, 7, 7, 40, 0, 12);
            gquad(-38, -14, -7, -7, 0, 12); gquad(7, -14, 36, -7, 0, 12); gquad(7, 7, 34, 14, 0, 12); END();
            C(226, 228, 244);
            BIND(tRoadEW); BEGIN(GL_QUADS); gquad(-40, -4, 40, 4, 0, 8); END();
            BIND(tRoad); BEGIN(GL_QUADS); gquad(-4, -40, 4, -4, 0, 8); gquad(-4, 4, 4, 40, 0, 8); END();
            BIND(0);
            for (int i = -9; i <= 9; i++) if (i < -1 || i > 1) {
                gbox(i * 4.0f, 0.02f, -0.07f, i * 4.0f + 1.7f, 0.035f, 0.07f, 196, 162, 62);
                gbox(-0.07f, 0.02f, i * 4.0f, 0.07f, 0.035f, i * 4.0f + 1.7f, 196, 162, 62);
            }
            for (int i = 0; i < 2; i++) {
                float lx = LAMP_POS[cur][i][0], lz = LAMP_POS[cur][i][1], lh = LAMP_POS[cur][i][2];
                gbox(lx - 0.07f, 0, lz - 0.07f, lx + 0.07f, lh - 0.20f, lz + 0.07f, 46, 44, 52);
                gbox(lx - 0.20f, lh - 0.28f, lz - 0.20f, lx + 0.20f, lh - 0.04f, lz + 0.20f, 64, 56, 50);
                gbox(lx - 0.12f, lh - 0.34f, lz - 0.12f, lx + 0.12f, lh - 0.26f, lz + 0.12f, 206, 172, 108);
            }
            /* loading dock platform, crates, barrels and a dock lamp over the bay */
            gbox(13, 0, -14, 35, 0.42f, -11.6f, 84, 68, 56);
            for (int i = 0; i < 6; i++) { float x = 15 + i * 3.3f; gbox(x, 0, -13.2f, x + 1.5f, 1.1f, -12.0f, 112, 82, 48); gbox(x + 0.15f, 1.1f, -13.05f, x + 1.35f, 1.22f, -12.15f, 142, 108, 64); }
            gbox(27.5f, 0, -10.4f, 29.0f, 1.0f, -9.2f, 78, 70, 54); gbox(29.4f, 0, -10.2f, 30.6f, 0.8f, -9.4f, 96, 58, 38);
            /* the cross wall on the south-west lot */
            gbox(-38, 0, 12.0f, -9, 3.2f, 12.5f, 96, 58, 46);
            for (int i = 0; i < 12; i++) { float x = -37.4f + i * 2.4f; gbox(x, 0.25f, 12.48f, x + 0.08f, 3.0f, 12.56f, 128, 82, 62); }
            gbox(-24.2f, 0.8f, 12.56f, -23.4f, 2.9f, 12.68f, 228, 218, 192);
            gbox(-25.1f, 1.55f, 12.56f, -22.5f, 2.15f, 12.68f, 228, 218, 192);
            /* door posts at the final warehouse (fire orange) and the docks (blue) */
            gbox(-25.5f, 0, -14.0f, -25.2f, 1.5f, -13.7f, 84, 22, 22); gbox(-25.55f, 1.5f, -14.05f, -25.15f, 1.8f, -13.65f, 255, 138, 70);
            gbox(-22.5f, 0, -14.0f, -22.2f, 1.5f, -13.7f, 84, 22, 22); gbox(-22.55f, 1.5f, -14.05f, -22.15f, 1.8f, -13.65f, 255, 138, 70);
            gbox(23.3f, 0, -14.0f, 23.6f, 1.35f, -13.7f, 24, 40, 54); gbox(23.25f, 1.35f, -14.05f, 23.65f, 1.6f, -13.65f, 140, 190, 220);
            gbox(24.4f, 0, -14.0f, 24.7f, 1.35f, -13.7f, 24, 40, 54); gbox(24.35f, 1.35f, -14.05f, 24.75f, 1.6f, -13.65f, 140, 190, 220);
            gtree(-38, 30, 0.9f); gtree(38, 30, 1.0f); gtree(-38, -17, 0.9f);
            gbarrier(-36.55f, -4.0f, -36.25f, 4.0f);            // west end shut: no loop
        } else if (cur == 6) {
            /* ---- THE PYRAMID: car park, fence, lit cap and the BASS PRO arena ---- */
            BIND(tWalk); BEGIN(GL_QUADS); C(255, 255, 255);
            gquad(-34, -14, -4, 14, 0, 12); gquad(4, -14, 34, 14, 0, 12);
            gquad(-7, 14, -4, 40, 0, 12); gquad(4, 14, 7, 40, 0, 12); END();
            C(226, 228, 244);
            BIND(tRoad); BEGIN(GL_QUADS); gquad(-4, -14, 4, 40, 0, 8); END();
            BIND(0);
            for (int i = -2; i <= 9; i++) { float z = i * 4.0f; if (z > -12.0f && z < 38.0f) gbox(-0.07f, 0.02f, z, 0.07f, 0.035f, z + 1.7f, 196, 162, 62); }
            /* painted bays in the car park */
            for (int i = 0; i < 5; i++) {
                gbox(-31.0f + i * 5.6f, 0.02f, -12.0f, -30.86f + i * 5.6f, 0.04f, -5.0f, 222, 222, 226);
                gbox(9.4f + i * 5.6f, 0.02f, -12.0f, 9.54f + i * 5.6f, 0.04f, -5.0f, 222, 222, 226);
            }
            /* chain fence around the lot, open at the road */
            for (int i = 0; i <= 6; i++) {
                float z = -12.0f + i * 4.2f;
                gbox(-34.1f, 0, z - 0.08f, -33.94f, 1.35f, z + 0.08f, 76, 80, 86);
                gbox(33.94f, 0, z - 0.08f, 34.1f, 1.35f, z + 0.08f, 76, 80, 86);
                if (i < 6) { gbox(-34.05f, 1.05f, z, -33.99f, 1.17f, z + 4.2f, 104, 108, 116); gbox(33.99f, 1.05f, z, 34.05f, 1.17f, z + 4.2f, 104, 108, 116); }
            }
            for (int i = 0; i < 6; i++) {
                float x = -33.5f + i * 6.2f;
                if (x < -5.0f) gbox(x, 0, 13.92f, x + 0.16f, 1.35f, 14.08f, 76, 80, 86);
                gbox(x + 0.6f, 0, 13.92f, x + 0.76f, 1.35f, 14.08f, 76, 80, 86);
            }
            gbox(-34.0f, 1.05f, 13.96f, -5.0f, 1.17f, 14.04f, 104, 108, 116);
            gbox(5.0f, 1.05f, 13.96f, 34.0f, 1.17f, 14.04f, 104, 108, 116);
            for (int i = 0; i < 2; i++) {
                float lx = LAMP_POS[cur][i][0], lz = LAMP_POS[cur][i][1], lh = LAMP_POS[cur][i][2];
                gbox(lx - 0.07f, 0, lz - 0.07f, lx + 0.07f, lh - 0.20f, lz + 0.07f, 46, 44, 52);
                gbox(lx - 0.20f, lh - 0.28f, lz - 0.20f, lx + 0.20f, lh - 0.04f, lz + 0.20f, 64, 56, 50);
                gbox(lx - 0.12f, lh - 0.34f, lz - 0.12f, lx + 0.12f, lh - 0.26f, lz + 0.12f, 206, 172, 108);
            }
            /* the cap glowing at the top of the Pyramid */
            gbox(-2.6f, 8.3f, -26.5f, 2.6f, 9.15f, -22.5f, 255, 218, 132);
            gbox(-1.2f, 9.15f, -25.6f, 1.2f, 9.55f, -23.4f, 255, 242, 190);
            gbox(-1.9f, 0, -12.5f, -1.5f, 1.65f, -12.1f, 54, 44, 92); gbox(-1.95f, 1.65f, -12.55f, -1.45f, 1.95f, -12.05f, 255, 204, 110);
            gbox(1.5f, 0, -12.5f, 1.9f, 1.65f, -12.1f, 54, 44, 92); gbox(1.45f, 1.65f, -12.55f, 1.95f, 1.95f, -12.05f, 255, 204, 110);
            gtree(-32, 30, 0.9f); gtree(32, 30, 0.9f); gtree(-36, -18, 0.9f);
        } else {
            /* ---- FRAYSER / RALEIGH: a main street crossed by a market street, every shop on a sidewalk ---- */
            BIND(tWalk); BEGIN(GL_QUADS); C(255, 255, 255);
            gquad(-40, 2, 40, 5, 0, 12); gquad(-40, 9, 40, 12, 0, 12);
            gquad(-7, -40, -4, 2, 0, 12); gquad(4, -40, 7, 2, 0, 12);
            gquad(-7, 12, -4, 40, 0, 12); gquad(4, 12, 7, 40, 0, 12); END();
            C(226, 228, 244);
            BIND(tRoadEW); BEGIN(GL_QUADS); gquad(-40, 5, 40, 9, 0, 8); END();
            BIND(tRoad); BEGIN(GL_QUADS); gquad(-4, -40, 4, 5, 0, 8); gquad(-4, 9, 4, 40, 0, 8); END();
            BIND(0);
            for (int i = -9; i <= 9; i++) {
                float z = i * 4.0f, x = i * 4.0f;
                if (i && (z < 2.0f || z > 12.0f)) gbox(-0.07f, 0.02f, z, 0.07f, 0.035f, z + 1.7f, 196, 162, 62);
                if (i && (x < -4.0f || x > 4.0f)) gbox(x, 0.02f, 6.93f, x + 1.7f, 0.035f, 7.07f, 196, 162, 62);
            }
            for (int i = 0; i < 2; i++) {
                float lx = LAMP_POS[cur][i][0], lz = LAMP_POS[cur][i][1], lh = LAMP_POS[cur][i][2];
                gbox(lx - 0.07f, 0, lz - 0.07f, lx + 0.07f, lh - 0.20f, lz + 0.07f, 46, 44, 52);
                gbox(lx - 0.20f, lh - 0.28f, lz - 0.20f, lx + 0.20f, lh - 0.04f, lz + 0.20f, 64, 56, 50);
                gbox(lx - 0.12f, lh - 0.34f, lz - 0.12f, lx + 0.12f, lh - 0.26f, lz + 0.12f, 206, 172, 108);
            }
            if (cur == 1) {
                /* FRAYSER: TAPE ROOM and CORNER MARKET north, DICE HOUSE west and THE PALOMINO east on the market street */
                gbox(15.5f, 0, 11.55f, 15.8f, 1.35f, 11.85f, 60, 16, 22); gbox(15.45f, 1.35f, 11.5f, 15.85f, 1.6f, 11.9f, 255, 196, 96);
                gbox(20.2f, 0, 11.55f, 20.5f, 1.35f, 11.85f, 60, 16, 22); gbox(20.15f, 1.35f, 11.5f, 20.55f, 1.6f, 11.9f, 255, 196, 96);
                gbox(-27.2f, 0, 11.55f, -26.9f, 1.35f, 11.85f, 18, 40, 26); gbox(-27.25f, 1.35f, 11.5f, -26.85f, 1.6f, 11.9f, 120, 236, 150);
                gbox(-22.8f, 0, 11.55f, -22.5f, 1.35f, 11.85f, 18, 40, 26); gbox(-22.85f, 1.35f, 11.5f, -22.45f, 1.6f, 11.9f, 120, 236, 150);
                gbox(-11.2f, 0, 10.15f, -8.6f, 0.42f, 10.75f, 72, 60, 46); gbox(-11.2f, 0.42f, 10.2f, -10.9f, 0.92f, 10.7f, 72, 60, 46); gbox(-8.9f, 0.42f, 10.2f, -8.6f, 0.92f, 10.7f, 72, 60, 46);
                gbox(8.4f, 0, 10.0f, 9.4f, 0.9f, 10.5f, 24, 24, 30); gbox(8.55f, 0.9f, 10.1f, 9.25f, 1.15f, 10.4f, 18, 18, 24);
                gbox(-11.2f, 0, -11.2f, -8.6f, 1.5f, -9.1f, 34, 54, 40); gbox(-11.4f, 1.5f, -11.4f, -8.4f, 1.65f, -8.9f, 26, 38, 32);
                gtree(-36, -22, 1.0f); gtree(36, -24, 1.0f); gtree(-36, 32, 0.9f); gtree(36, 34, 0.9f);
                gbarrier(-4.0f, 34.25f, 4.0f, 34.55f);
                gbarrier(-36.55f, 5.0f, -36.25f, 9.0f);
                gbarrier(36.25f, 5.0f, 36.55f, 9.0f);
            } else {
                /* RALEIGH: RALEIGH GROCERY and RALEIGH TAPES north, JUKE JOINT south-east of the crossing */
                gbox(13.2f, 0, 11.55f, 13.5f, 1.35f, 11.85f, 36, 28, 68); gbox(13.15f, 1.35f, 11.5f, 13.55f, 1.6f, 11.9f, 110, 236, 222);
                gbox(22.5f, 0, 11.55f, 22.8f, 1.35f, 11.85f, 36, 28, 68); gbox(22.45f, 1.35f, 11.5f, 22.85f, 1.6f, 11.9f, 110, 236, 222);
                gbox(19.6f, 1.9f, 11.35f, 19.9f, 2.15f, 11.65f, 110, 236, 222);
                gbox(6.0f, 0, 10.15f, 8.6f, 0.42f, 10.75f, 72, 60, 46); gbox(6.0f, 0.42f, 10.2f, 6.3f, 0.92f, 10.7f, 72, 60, 46); gbox(8.3f, 0.42f, 10.2f, 8.6f, 0.92f, 10.7f, 72, 60, 46);
                gbox(-6.2f, 0, 10.0f, -5.2f, 0.9f, 10.5f, 24, 24, 30); gbox(-6.05f, 0.9f, 10.1f, -5.35f, 1.15f, 10.4f, 18, 18, 24);
                gbox(29.0f, 0, 16.0f, 31.2f, 1.5f, 18.0f, 34, 44, 52); gbox(28.8f, 1.5f, 15.8f, 31.4f, 1.65f, 18.2f, 26, 32, 38);
                gtree(-36, -22, 1.0f); gtree(36, -24, 1.0f); gtree(-36, 32, 0.9f); gtree(36, 34, 0.9f);
                gbarrier(-4.0f, -34.55f, 4.0f, -34.25f);
                gbarrier(-36.55f, 5.0f, -36.25f, 9.0f);
                gbarrier(36.25f, 5.0f, 36.55f, 9.0f);
            }
        }
        if (g == 0 && gq == 1) {
            /* the K-BLK 97.1 billboard on the north side of Jackson (only recorded into its own quadrant) */
            gbox(11.2f, 0, -10.5f, 11.5f, 3.4f, -10.2f, 40, 40, 48);
            gbox(16.5f, 0, -10.5f, 16.8f, 3.4f, -10.2f, 40, 40, 48);
            float lx0 = 10.5f - gox, lx1 = 17.5f - gox, lz = -10.16f - goz;
            BIND(tBoard);
            BEGIN(GL_QUADS);
            C(255, 255, 255);
            T(0, 64); V(lx0, 3.3f, lz); T(128, 64); V(lx1, 3.3f, lz); T(128, 0); V(lx1, 6.3f, lz); T(0, 0); V(lx0, 6.3f, lz);
            END();
            BIND(0);
            C(255, 255, 255);
        }
        dl_ground[gq] = rec_end();
    }
    for (int i = 0; i < dd->nb; i++) {
        const Bldg *b = &dd->b[i];
        if (!btex[cur][i]) btex[cur][i] = load_pal16(btex_for(b), 128, 64);
        rec_begin();
        poly(31, 0);
        BIND(0);
        float w = (b->x1 - b->x0) / 2, d = (b->z1 - b->z0) / 2, h = b->h;
        box(-w, 0, -d, w, h, d, b->r, b->g, b->b);
        box(-w - 0.2f, h, -d - 0.2f, w + 0.2f, h + 0.3f, d + 0.2f, b->r * 3 / 5, b->g * 3 / 5, b->b * 3 / 5);
        float fz = b->face == 0 ? d + 0.03f : -d - 0.03f, fw = w > 9 ? 9 : w, fh = h > 6 ? 6 : h;                 // storefront texture centred on the door
        BIND(btex[cur][i]); BEGIN(GL_QUADS); C(255, 255, 255);
        if (b->face == 0) { T(0, 64); V(-fw, 0, fz); T(128, 64); V(fw, 0, fz); T(128, 0); V(fw, fh, fz); T(0, 0); V(-fw, fh, fz); }
        else { T(0, 64); V(fw, 0, fz); T(128, 64); V(-fw, 0, fz); T(128, 0); V(-fw, fh, fz); T(0, 0); V(fw, fh, fz); }
        END(); BIND(0);
        float mz = b->face == 0 ? d : -d - 1.2f;
        box(-1.1f, 0.01f, mz, 1.1f, 0.04f, mz + 1.2f, 240, 220, 80);                                              // yellow doormat marks the way in
        dl_bldg[i] = rec_end();
    }
    rec_pool(NULL, 0);
    nn = dd->nn;
    for (int i = 0; i < nn; i++) {
        const NpcDef *d = &dd->n[i];
        int li = d->looki ? d->looki - 1 : d->cast - 100;
        N[i] = (Npc){ .lk = town_look(li), .x = d->x, .z = d->z, .hx = d->x, .hz = d->z, .yaw = 180, .timer = 60 + i * 37, .d = d };
    }
    if (cur == 5) robes_init(); else robes_reset_cur = -1;
    glClearColor(dd->sky[0], dd->sky[1], dd->sky[2], 31);
    traffic_init();
    bgm_start(dd->bgm);
}

static void robes_init(void)
{
    if (!robes_ready) {
        npc_look(&robe_look, 0, 5, HAIR_BALD, 0, 1, 0, 0, 0, 0, 1.06f, 1.02f);   /* black robe, hooded shadow */
        robes_ready = 1;
    }
    static const float RX[4] = { 16.0f, 21.0f, 26.0f, 31.0f }, RZ[4] = { -11.8f, -11.8f, -11.8f, -11.8f };
    for (int i = 0; i < 4; i++) { robes[i].x = robes[i].hx = RX[i]; robes[i].z = robes[i].hz = RZ[i]; robes[i].run = 0; }
    robes_reset_cur = 5;
}

static void robes_update(float px, float pz)
{
    if (cur != 5 || world_ending == 1) return;                 /* BURN ending: the watchers leave the docks */
    if (robes_reset_cur != 5 || !robes_ready) robes_init();
    for (int i = 0; i < 4; i++) {
        Robe *r = &robes[i];
        float dx = r->x - px, dz = r->z - pz, d2 = dx * dx + dz * dz;
        if (d2 < 64.0f) r->run = 70;                            /* player close: scatter */
        float sp = 0.0f;
        if (r->run > 0) {
            r->run--;
            float d = sqrtf(d2); if (d < 0.01f) { dx = (i & 1) ? 1.0f : -1.0f; dz = (i & 2) ? 1.0f : -1.0f; d = 1.4f; }
            dx /= d; dz /= d; sp = 0.085f;
            float nx = r->x + dx * sp, nz = r->z + dz * sp;
            if (nx < -37.0f) nx = -37.0f; else if (nx > 37.0f) nx = 37.0f;
            if (nz < -37.0f) nz = -37.0f; else if (nz > 37.0f) nz = 37.0f;
            if (!blocked(nx, r->z)) r->x = nx;
            if (!blocked(r->x, nz)) r->z = nz;
        } else {
            float hx = r->hx - r->x, hz = r->hz - r->z, hd = sqrtf(hx * hx + hz * hz);
            if (hd > 0.15f) { sp = 0.018f; float nx = r->x + hx / hd * sp, nz = r->z + hz / hd * sp; if (!blocked(nx, r->z)) r->x = nx; if (!blocked(r->x, nz)) r->z = nz; }
        }
    }
}

static void robes_draw(float camx, float camz, float scy, float ccy)
{
    if (cur != 5 || !robes_ready || world_ending == 1) return;
    for (int i = 0; i < 4; i++) {
        Robe *r = &robes[i];
        float dx = r->x - camx, dz = r->z - camz;
        if (dx * dx + dz * dz > 400.0f || !in_view(dx, dz, scy, ccy, 1.5f)) continue;
        float yaw = atan2f(r->x - 0.0f, r->z - 0.0f) * 57.3f;
        (void)yaw;
        Pose rp; walk_pose_simple(&rp, frame * 0.22f + i * 1.7f, r->run > 0 ? 0.07f : 0.018f, 1);
        wr_lod = 1; draw_wrestler(&robe_look, r->x, r->z, r->run > 0 ? atan2f(r->x, r->z) * 57.3f : 0.0f, &rp, 22); wr_lod = 0;
        /* torch: stick, flame and a small orange pool on the bricks */
        raw_box(r->x - 0.05f, 0.75f, r->z - 0.05f, r->x + 0.05f, 1.55f, r->z + 0.05f, 92, 62, 38);
        int fl = (int)(frame * 0.35f + i * 1.4f) & 3;
        raw_box(r->x - 0.08f, 1.50f, r->z - 0.08f, r->x + 0.08f, 1.68f + (fl & 1) * 0.06f, r->z + 0.08f, 255, 186, 66);
        raw_box(r->x - 0.04f, 1.66f, r->z - 0.04f, r->x + 0.04f, 1.86f + (fl & 1) * 0.08f, r->z + 0.04f, 255, 238, 160);
        glow_disc(r->x, r->z, 1.5f, 255, 132, 42, 10 + (fl & 1), 45);
    }
}

static void door_pos(const Bldg *b, float *x, float *z) { *x = (b->x0 + b->x1) / 2; *z = b->face == 0 ? b->z1 + 0.9f : b->z0 - 0.9f; }

// ---------------------------------------------------------------- phone (bottom screen)
static u16 *sub;
static int talk_npc = -1, talk_line, talk_chars, talk_warm, prompt_door = -1, prompt_exit = -1;
int world_near_hooker = -1, world_near_dice = -1, world_near_npc = -1;   /* nearby talkable person / hooker / dice crate, and probe hooks */

/* ---- pimping quest helpers ---- */
static int hooker_slot(const NpcDef *d)
{
    if (!d || d->act != 6) return -1;
    for (int i = 0; i < PIMP_GIRLS; i++) if (d->fs == pimp_hooker_fs[i]) return i;
    return -1;
}
static void hooker_prompt_text(char *b, int n)
{
    int slot = world_near_hooker >= 0 ? hooker_slot(N[world_near_hooker].d) : -1;
    int crew = pimp_crew_count();
    if (slot >= 0 && hooker_trust[slot] >= 2)
        snprintf(b, n, "CREW %d/6  SAFE %d/3  A: DATE $40", crew, pimp_safe);
    else
        snprintf(b, n, "A: DATE $40  TRUST %d/2  CREW %d/6", slot >= 0 ? hooker_trust[slot] : 0, crew);
}
/* conversation stages: greeting lines, the hub of topics, the reply to a topic, and the two question screens */
enum { TS_LINES, TS_HUB, TS_REPLY, TS_ASK, TS_ASK2 };
static int talk_stage, talk_sel, talk_ans;
static int talk_mask, talk_delta;               /* topics already asked this talk, last friendship change */
static char talk_buf[360];                      /* the reply that depends on what you just said (was 120: a long name in the intro line ran past it and into who_player) */
static int who_player;                          /* the wrestler picked for the town (SQUID and AUSTIN can date) */
/* the friendships and the one romance; both go into the save file */
signed char friend_pts[52];
signed char love_pts[4];
int drinks;                        // beers drunk, one wears off every game hour
int ring_grade_sum, ring_matches;  // the critic's scores, for the work rate
int start_bonus_paid;              // a starting cash bonus is paid once per character
int drunk_level(void) { return drinks > 8 ? 2 : drinks >= 2 ? 1 : 0; }
int drink_power(void) { return drinks >= 2 ? 5 : 4; }   // damage is multiplied by this and divided by four
/* How hard the town thinks you work: the shifts you have done and the grades you have earned in the ring,
 * 0..10. Shops and people read it, so a wrestler who works gets a different town from one who does not. */
int work_rate(void)
{
    int s = shifts_done > 10 ? 10 : shifts_done;
    int g = ring_matches ? ring_grade_sum / ring_matches : 0;
    int r = (s + g / 20 + 1) / 2;
    if (r < 0) r = 0;
    if (r > 10) r = 10;
    return r;
}
int train_pts;                    // hours on the gym weights, 0..10; the ring reads it as extra damage
static int train_day = -1;        // one session a day
/* An hour on the weights at the LAKEWOOD GYM. Each point lands as extra damage in the ring, so a wrestler who
 * trains wins more of the close ones. One session a day, and it is saved. */
const char *gym_train(void)
{
    static char msg[92];
    if (train_pts >= 10) return "TEN. THE GYM HAS NOTHING LEFT TO GIVE YOU.";
    if (train_day == day_no) return "YOU TRAINED TODAY. THE MUSCLES NEED A DAY.";
    train_day = day_no; train_pts++;
    life_advance(60);
    sprintf(msg, "AN HOUR OF TRAINING. POWER %d/10: YOUR BLOWS LAND HARDER IN THE RING.", train_pts);
    game_save();
    return msg;
}
signed char lover, lover_gift;
static const char *const LOVER_NAME[4] = { "", "JANICE", "HEMAVATI", "MARIAH" };

/* ---- the life sim: the clock, a job, an apartment you rent, the things you put in it, who you are seeing and
 * the three ICW belts. world.c owns the state, caw.c puts it in the save, rooms.c reads it and match.c keeps the
 * belts up to date. */
int clock_min = 22 * 60 + 40, day_no = 1, life_rent_day = 0;
int job = JOB_NONE;
u8 apartment;
u16 owned;
u8 food_days;                    // days the Walton Market food basket lasts
signed char dating = -1, movein = -1;
u8 club_like[CLUB_N], club_tips[CLUB_N], club_num;
/* club_num bits 0-1 are the dancers' numbers, bit 2 marks that the first-morning cutscene has played,
 * bit 3 marks that Viper has the partner locked in the flat, and bits 4-6 count the days since he last
 * gave her snacks (0..6). It is saved with the rest of club_num, so the save size does not move. */
#define CLUB_MORNING BIT(2)
#define CLUB_LOCKED BIT(3)
#define CLUB_SNACK_MASK (u8)(7 << 4)
#define CLUB_FAMILY_GIFT BIT(7)   /* one family gift per day, shared by all family members */
int life_first_morning(void) { return dating >= 0 && !(club_num & CLUB_MORNING); }
void life_first_morning_done(void) { club_num |= (u8)CLUB_MORNING; }
static void morning_reset(void) { club_num &= (u8)~CLUB_MORNING; }
static void lock_clear(void) { club_num &= (u8)~(CLUB_LOCKED | CLUB_SNACK_MASK); }
int life_locked(void) { return (club_num & CLUB_LOCKED) && dating >= 0 && movein >= 0 && movein == dating; }
int life_snack_days(void) { return (club_num >> 4) & 7; }
void life_snack_give(void) { club_num &= (u8)~CLUB_SNACK_MASK; }
void life_unlock(void) { lock_clear(); }
signed char deco_dx[SHOP_COUNT], deco_dz[SHOP_COUNT];   // where the flat's furniture has been moved to
signed char belt_holder[BELT_COUNT] = { C_VIPER, C_MICHELLE, C_DANNY };
u8 player_belts;
/* ---- places to rent: three apartments (room 16) and three houses (room 29). Each has its own deposit and
 * weekly rent; apartment/bit 0 + home index in bits 1-3 keeps all of it in the one saved byte. */
typedef struct { const char *name; u8 room; int deposit, rent; } HomeDef;
static const HomeDef HOMES[HOME_COUNT] = {
    { "BLOCK 7 APARTMENTS", 16, 300, 50 },
    { "SMOKEY CITY LOFTS", 16, 350, 60 },
    { "WEST END APTS", 16, 250, 40 },
    { "MAPLE ST HOUSES", 29, 400, 70 },
    { "HOUSE 9", 29, 350, 60 },
    { "CREEK HOUSE", 29, 300, 55 },
};
#define POWER_WEEK 20
int life_home_id(void)
{
    if (!(apartment & 1)) return -1;
    int h = (apartment >> 1) & 7;
    return h < HOME_COUNT ? h : 0;
}
int life_home_room(void)
{
    int h = life_home_id();
    return h < 0 ? -1 : HOMES[h].room;
}
static int rent_home_of(const Bldg *b)
{
    if (b->kind != K_ROOM) return -1;
    for (int i = 0; i < HOME_COUNT; i++) if (!strcmp(b->name, HOMES[i].name)) return i;
    return -1;
}
/* ---- messages on the phone: one line at a time, so the town can tell you what changed ---- */
static char life_note[48];
static int life_note_t;
void life_say(const char *s) { strncpy(life_note, s, 47); life_note[47] = 0; life_note_t = 360; }

static int show_wins, show_msg_t;   // this session's wins toward the World Title, and the message timer
void life_new_game(void)
{
    clock_min = 22 * 60 + 40; day_no = 1; life_rent_day = 0; job = JOB_NONE;
    apartment = 0; owned = 0; dating = -1; movein = -1;
    belt_holder[BELT_WORLD] = C_VIPER; belt_holder[BELT_WOMENS] = C_MICHELLE; belt_holder[BELT_EXTREME] = C_DANNY;
    player_belts = 0;
    drinks = 0; wage_owed = 0; job_pay_day = -1; shifts_done = 0;
    ring_grade_sum = ring_matches = 0; start_bonus_paid = 0;
    memset(friend_pts, 0, sizeof friend_pts);      // a new game starts with no friends and no partner
    memset(love_pts, 0, sizeof love_pts);
    lover = 0; lover_gift = 0;
    memset(club_like, 0, sizeof club_like); memset(club_tips, 0, sizeof club_tips); club_num = 0;
    memset(deco_dx, 0, sizeof deco_dx); memset(deco_dz, 0, sizeof deco_dz);
    show_wins = 0; show_msg_t = 0;
    food_days = 0; life_note_t = 0;
    train_pts = 0; train_day = -1;
    job_shift_day = -1;                            // a shift is once a day, and a new game has not worked yet
}
const char *clock_str(void)
{
    static const char *DOW[7] = { "MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN" };
    static char b[12];
    int d = (day_no - 1) % 7; if (d < 0) d += 7;
    sprintf(b, "%s %02d:%02d", DOW[d], clock_min / 60, clock_min % 60);
    return b;
}
void life_advance(int minutes)
{
    if (minutes <= 0) return;
    clock_min += minutes;
    while (clock_min >= 1440) {
        clock_min -= 1440; day_no++;
        lover_gift = 0;                                            /* a new day: the present can be given again */
        club_num &= (u8)~CLUB_FAMILY_GIFT;                         /* a new day: family can give a gift again */
        if (drinks) drinks--;                                      /* one drink wears off each hour */
        if (food_days && --food_days == 0) { owned &= (u16)~BIT(SHOP_FOOD); life_say("THE FOOD BASKET IS EMPTY."); }
        int hid = life_home_id();
        if (hid >= 0 && day_no > life_rent_day) {                  /* rent and power are due every seven days */
            int bill = HOMES[hid].rent + POWER_WEEK;
            if (money >= bill) { money -= bill; life_rent_day = day_no + 6; life_say("RENT AND POWER PAID."); }
            else { apartment = 0; movein = -1; lock_clear(); life_say("YOU ARE BEHIND ON THE RENT."); }
        } else if (hid >= 0 && day_no + 1 >= life_rent_day) life_say("RENT IS DUE TOMORROW.");
        else life_say("A NEW DAY.");
        if (life_locked()) {                                       /* Viper's locked partner: a week without snacks */
            int sd = life_snack_days() + 1;
            if (sd >= 7) {
                lock_clear(); dating = -1; movein = -1;
                life_say("SHE RAN AWAY. THE POLICE ARE LOOKING FOR VIPER.");
            } else {
                club_num = (u8)((club_num & ~CLUB_SNACK_MASK) | (sd << 4));
                if (sd >= 5) life_say(sd >= 6 ? "SHE IS WATCHING THE DOOR. GIVE HER SNACKS." : "SHE IS GETTING HUNGRY. SNACKS WOULD HELP.");
            }
        }
    }
}
/* ---- the show: doors at seven, a booked card, and a purse that doubles on the night ---- */
static int show_night(void) { int h = clock_min / 60; return h >= 19 && h < 23; }
static int card_opponent(void)
{
    static const int CARD[8] = { C_SLOT1, C_SLOT2, C_SLOT3, C_SLOT4, C_SLOT5, C_SLOT6, C_SLOT7, C_SLOT8 };
    return CARD[(day_no * 3 + 1) % 8];
}
/* The show night: what the last match paid, and the World Title once three shows are won. The purse and the
 * title both go into the save with the rest of the money. */
static char show_msg[40], show_sub[40] = "THE CARD IS OPEN TONIGHT";
/* The MPD: a white squad car with the blue and gold stripe. It drifts down the road when the heat is off; at
 * 2+ HEAT stars it turns and chases the player, and close enough it makes the BUSTED stop (GTA wanted rules). */
static int cop_on, cop_t = 2400, cop_dir, cop_bust_cd;
static float cop_x, cop_z, cop_a;
static int cop_mode, cop_lost_t;                 /* cop_mode: 0 patrol, 1 chase; cop_lost_t: frames out of sight */
static int fc_on, fc_t, fc_shoot_t, fc_bust_cd;   /* foot patrol at 3+ stars */
static float fc_x[2], fc_z[2], fc_a[2];
static float cop_lsx, cop_lsz;                   /* the last place the squad saw the player (it searches there) */
/* Cars are Regals in five paints (0 is the player's black cherry). Traffic and parked cars share one pool of
 * two per block; the player can jack any of them with A, and the car left behind stays parked (GTA car theft). */
static const int CAR_PAL[5][3] = { { 92, 12, 20 }, { 132, 110, 64 }, { 38, 76, 62 }, { 74, 88, 110 }, { 118, 30, 34 } };
typedef struct { float x, z, a, speed; u8 on, col, parked; } TCar;
static TCar tcar[2];
/* three real vehicle classes: 0 Regal sedan, 1 coupe, 2 van. The class lives in side arrays so the probe-visible
 * TCar layout stays 20 bytes. */
typedef struct { const char *name; float accel, brake, top_light, top_car, steer, hl, hw; } CarClass;
static const CarClass CAR_CLASS[3] = {
    { "REGAL", 0.040f, 0.065f, 0.42f, 0.56f, 2.40f, 2.04f, 0.90f },
    { "COUPE", 0.052f, 0.072f, 0.47f, 0.61f, 2.85f, 1.92f, 0.86f },
    { "VAN",   0.029f, 0.085f, 0.34f, 0.45f, 1.85f, 2.12f, 0.96f },
};
static u8 tcar_kind[2] = { 0, 0 }, car_kind = 0;
static int horn_t = 0, crash_t = 0;
static float body_roll = 0;
typedef struct { float x, z, a, speed; } Car;
static Car car;
static int car_col;                              /* paint of the car the player drives (index into CAR_PAL) */
static int in_car, near_car, near_tcar = -1, road_moved;
/* the GTA-style waypoint (probe reads these): 1 producer leader (gold), 2 press at the studio (amber),
 * 3 sell on the corner (green), 4 road out toward the TAPE LAB (gold). */
int obj_kind;
float obj_x, obj_z;
enum { OBJ_NONE, OBJ_LEADER, OBJ_PRESS, OBJ_SELL, OBJ_ROUTE, OBJ_RECORD, OBJ_FINAL };
/* ---- MS-15: the car radio stations, the district card and the VHS popups ------------------------- */
static int station = 0;                  /* 0 K-BLK 97.1 (the block), 1 SIGIL TAPE 108.9 (your studio track), 2 off */
static int dcard_t = 0, dcard_d = 0;     /* the GTA-style district card on the bottom screen */
static int pop_t = 0, pop_kind = 0;      /* the station logo popup when you get in the car or turn the dial */
static int amb_t = 200;                  /* frames to the next piece of night ambience */
static const char *station_short(void)
{
    if (station == 1) return "SIGIL TAPE";
    if (station == 2) return "NO RADIO";
    return "K-BLK 97.1";
}
static void station_apply(void)
{
    if (station == 1) {
        if (!phonk_radio_on()) phonk_radio(1);
    } else {
        if (phonk_radio_on()) phonk_radio(0);
        if (station == 2) { if (bgm_now() >= 0) bgm_stop(); }
        else if (bgm_now() < 0) bgm_start(dd->bgm);
    }
}
static void station_switch(void)
{
    station = (station + 1) % 3;
    station_apply();
    pop_t = 110; pop_kind = station + 1;
    sfx(SFX_UI);
}
/* GTA car theft: A next to a traffic or parked car takes it. The car you leave stays parked in that slot,
 * the stolen car becomes yours, its paint comes with it, and the theft adds a HEAT star. */
static void jack_car(int i)
{
    if (i < 0 || i >= 2 || !tcar[i].on) return;
    TCar old = tcar[i]; u8 old_kind = tcar_kind[i];
    tcar[i].x = car.x; tcar[i].z = car.z; tcar[i].a = car.a; tcar[i].speed = 0.0f;
    tcar[i].on = 1; tcar[i].parked = 1; tcar[i].col = (u8)(car_col < 0 || car_col > 4 ? 0 : car_col);
    tcar_kind[i] = car_kind;
    car.x = old.x; car.z = old.z; car.a = old.a; car.speed = 0.0f;
    car_col = old.col; car_kind = old_kind; body_roll = 0;
    in_car = 1; near_car = 0; near_tcar = -1; talk_npc = -1; prompt_door = -1; prompt_exit = -1;
    pop_t = 110; pop_kind = station + 1;
    sfx(SFX_UI);
    street_heat_add(1);
    { char cb[72]; snprintf(cb, sizeof cb, "%s TAKEN. THE MPD IS LOOKING.", CAR_CLASS[car_kind].name); life_say(old.parked ? cb : "CARJACKED. THE DRIVER BAILED. THE MPD IS LOOKING."); }
}

#define MX(x) (128 + (int)((x) * 2.6f))
#define MY(z) (96 + (int)((z) * 1.6f))

/* The phone base (header, roads, buildings and their names, exits, bottom bar) is static for a district, so it
 * is built once into phone_base and copied back before each HUD pass. Rebuilding it with every phone frame was
 * a large slice of the street frame rate. The parked car blip is drawn per frame instead. */
static u16 phone_base[256 * 192];
static int phone_base_dist = -1;
static void phone_static(void)
{
    u16 *fb = ui_back;
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(2, 3, 6));
    /* MS-15 VHS header: black tape bar, red tab, gold rule; district, station and clock ride on top */
    fill_rect(fb, 0, 0, 256, 22, RGB15(3, 4, 9));
    fill_rect(fb, 0, 0, 4, 22, RGB15(26, 7, 9));
    fill_rect(fb, 0, 21, 256, 23, RGB15(29, 23, 7));
    fill_rect(fb, 0, 23, 256, 24, RGB15(12, 8, 4));
    draw_text_fit(fb, font_ui_bin, 54, 2, dd->name, RGB15(28, 28, 31), 92);
    draw_text(fb, font_ui_bin, 104, 2, station_short(), RGB15(31, 26, 8));
    draw_text(fb, font_ui_bin, 170, 2, clock_str(), RGB15(22, 24, 30));
    /* the map: dark ground inside a thin gold frame */
    fill_rect(fb, 4, 25, 252, 167, RGB15(4, 4, 8));
    fill_rect(fb, 4, 25, 252, 26, RGB15(24, 18, 7)); fill_rect(fb, 4, 166, 252, 167, RGB15(24, 18, 7));
    fill_rect(fb, 4, 25, 5, 167, RGB15(24, 18, 7)); fill_rect(fb, 251, 25, 252, 167, RGB15(24, 18, 7));
    if (dd->ground == 0) { fill_rect(fb, 4, MY(-4), 252, MY(4), RGB15(11, 11, 15)); fill_rect(fb, MX(-4), 24, MX(4), 166, RGB15(11, 11, 15)); }
    if (dd->ground == 1) { fill_rect(fb, 4, MY(-9), 252, MY(10), RGB15(9, 9, 13)); fill_rect(fb, 4, MY(14), 252, MY(22), RGB15(12, 12, 16)); }
    if (dd->ground == 2) { fill_rect(fb, MX(-3), MY(-12), MX(3), 166, RGB15(18, 14, 9)); fill_rect(fb, MX(26), MY(16), 252, 160, RGB15(6, 12, 22)); }
    if (dd->ground == 3) { fill_rect(fb, MX(-3), 24, MX(3), 166, RGB15(18, 14, 9));                                                     // farm lane
                           fill_rect(fb, MX(-14), MY(17), MX(-3), MY(20), RGB15(24, 18, 8)); fill_rect(fb, MX(6), MY(2), MX(21), MY(17), RGB15(14, 22, 12)); }
    if (dd->ground == 4) {                                                                                                               // back road out of town
        if (ROAD[cur].axis) fill_rect(fb, 4, MY(-4), 252, MY(4), RGB15(18, 14, 9)); else fill_rect(fb, MX(-4), 24, MX(4), 166, RGB15(18, 14, 9));
    }
    if (dd->ground == 5) {                                                                                                               // Ponyville main street
        fill_rect(fb, MX(-4), 24, MX(4), 166, RGB15(11, 10, 14));
        fill_rect(fb, MX(-7), 24, MX(-4), 166, RGB15(14, 14, 20)); fill_rect(fb, MX(4), 24, MX(7), 166, RGB15(14, 14, 20));
    }
    if (dd->ground == 6 || dd->ground == 7) {                                                                                            // Four Corners / Riverside crossroads
        fill_rect(fb, 4, MY(-4), 252, MY(4), RGB15(11, 11, 15)); fill_rect(fb, MX(-4), 24, MX(4), 166, RGB15(11, 11, 15));
        fill_rect(fb, MX(-7), 24, MX(-4), 166, RGB15(14, 14, 20)); fill_rect(fb, MX(4), 24, MX(7), 166, RGB15(14, 14, 20));
    }
    if (dd->ground == 8) {                                                                                                               // Pyramid road and car park
        fill_rect(fb, MX(-4), MY(-14), MX(4), 166, RGB15(11, 11, 15));
        fill_rect(fb, MX(-34), MY(-14), MX(34), MY(14), RGB15(9, 10, 16));
        fill_rect(fb, MX(-4), MY(-14), MX(4), 166, RGB15(11, 11, 15));
    }
    for (int i = 0; i < dd->nb; i++) {
        const Bldg *b = &dd->b[i];
        int x0 = MX(b->x0), x1 = MX(b->x1), y0 = MY(b->z0), y1 = MY(b->z1);
        if (y0 < 24) y0 = 24;
        fill_rect(fb, x0, y0, x1 - 1, y1, CC_RGB(b->r * 2 / 3, b->g * 2 / 3, b->b * 2 / 3));
        float dx, dz; door_pos(b, &dx, &dz); fill_rect(fb, MX(dx) - 2, MY(dz) - 2, MX(dx) + 2, MY(dz) + 2, RGB15(31, 28, 8));
        if (b->kind == K_STUDIO) fill_rect(fb, MX(dx) - 4, MY(dz), MX(dx) + 4, MY(dz) + 1, RGB15(31, 28, 8));   /* the open music doors stand out on the map */
        else if (b->kind == K_ROOM) fill_rect(fb, MX(dx) - 4, MY(dz), MX(dx) + 4, MY(dz) + 1, RGB15(31, 10, 24));   /* clubs: pink */
        else if (b->kind == K_GAMBLE) fill_rect(fb, MX(dx) - 4, MY(dz), MX(dx) + 4, MY(dz) + 1, RGB15(10, 31, 16));  /* back rooms: green */
        else if (b->kind == K_FINAL) fill_rect(fb, MX(dx) - 5, MY(dz), MX(dx) + 5, MY(dz) + 1, RGB15(31, 10, 4));    /* final warehouse: fire orange */
        const char *nm = bname_map(b); char sh[10];
        if (text_width(font_ui_bin, nm) > x1 - x0 - 2) { int k = (x1 - x0) / 7; if (k > 9) k = 9; strncpy(sh, nm, k); sh[k] = 0; nm = sh; }
        draw_text_c(fb, font_ui_bin, (x0 + x1) / 2, (y0 + y1) / 2 - 6, nm, RGB15(31, 31, 31));
    }
    for (int i = 0; i < dd->ne; i++) fill_rect(fb, MX(dd->e[i].x) - 2, MY(dd->e[i].z) - 2, MX(dd->e[i].x) + 3, MY(dd->e[i].z) + 3, dd->e[i].to == 255 ? RGB15(20, 20, 24) : RGB15(10, 28, 14));
    draw_text(fb, font_ui_bin, 242, 29, "N", RGB15(31, 26, 8));        /* compass on the radar */
    fill_rect(fb, 242, 39, 250, 41, RGB15(29, 23, 7));
    { int ty = 32 + (int)((frame * 7) % 128); fill_rect(fb, 6, ty, 250, ty + 1, RGB15(9, 9, 14)); }   /* a VHS tracking line */
    fill_rect(fb, 0, 170, 256, 192, RGB15(3, 3, 7)); fill_rect(fb, 0, 170, 256, 171, RGB15(29, 23, 7));
    { u32 *d = (u32 *)phone_base; const u32 *s = (const u32 *)fb; for (int i = 0; i < 256 * 192 / 2; i++) d[i] = s[i]; }
    phone_base_dist = cur;
}

static void wrap_text(u16 *fb, int x, int y, int w, const char *s, int n, u16 col)
{
    char line[64]; int ll = 0, cx = 0; char word[40]; int wl = 0, shown = 0;
    for (int i = 0;; i++) {
        char ch = s[i];
        if (shown >= n) ch = 0;
        if (ch == ' ' || ch == 0) {
            word[wl] = 0;
            int ww = text_width(font_ui_bin, word) + 4;
            if (cx + ww > w && ll) { line[ll] = 0; draw_text(fb, font_ui_bin, x, y, line, col); y += 13; ll = 0; cx = 0; }
            for (int k = 0; k < wl; k++) line[ll++] = word[k];
            line[ll++] = ' '; cx += ww; wl = 0;
            if (ch == 0) break;
        } else if (wl < 39) word[wl++] = ch;
        shown++;
    }
    line[ll] = 0; draw_text(fb, font_ui_bin, x, y, line, col);
}

/* ---- the choices in a conversation ---------------------------------------------------------------
 * A question with up to three answers, each with its own reply and a friendship step. Friendship runs
 * from -9 (hated enemy) to 9 (family). Bad answers, insults, car hits and breakups push it down; enough
 * bad interactions make an enemy. Adults of the other sex can be asked out at 2 friendship points; four
 * bisexual people (Monte, Victor, Misty and Ronda) can offer themselves to a same-sex player once
 * friendship is full (9) with a 50% chance each time you talk. Janice and Rhonda also have a 50% chance
 * to offer to sleep with any friendly wrestler (4+) regardless of sex. Hemavati flirts with Austin far
 * more often than with anyone else. */
static int npc_pts(const NpcDef *d)
{
    if (d->love) return love_pts[d->love];
    return d->fs ? friend_pts[d->fs] : 0;
}
static void npc_pts_set(const NpcDef *d, int v)
{
    if (v < -9) v = -9;
    if (v > 9) v = 9;
    if (d->love) love_pts[d->love] = v;
    else if (d->fs && d->fs < (int)sizeof friend_pts) friend_pts[d->fs] = v;
}
static const char *friend_label(const NpcDef *d, char *b, int n)
{
    int p = npc_pts(d);
    if (p >= 9) return "FAMILY";
    if (p <= -4) { snprintf(b, n, "ENEMY %d", -p); return b; }
    if (p < 0) { snprintf(b, n, "COLD %d", -p); return b; }
    if (p == 0) return "STRANGER";
    snprintf(b, n, "FRIEND %d", p);
    return b;
}
/* Family discount: 25% off at any room where a family member works. */
int family_discount_pct(int room_id)
{
    for (int di = 0; di < NDIST; di++)
        for (int ni = 0; ni < DIST[di].nn; ni++) {
            const NpcDef *d = &DIST[di].n[ni];
            if (npc_pts(d) < 9) continue;
            if (d->work < 0 || d->work >= DIST[di].nb) continue;
            const Bldg *b = &DIST[di].b[d->work];
            if (b->kind == K_ROOM && b->arg == room_id) return 25;
        }
    return 0;
}
/* ---- who you can court --------------------------------------------------------------------------
 * Every named person in the town can be a friend and, if they are the other half and you are both free,
 * more than that. Steve and Rebecca are the one exception: they are together in every story and stay that
 * way. The choices below the three normal answers are the life sim ones: ask them out, ask them to move in,
 * end it, or ask a friend for a small favour. */
enum { EXT_NONE, EXT_DATE, EXT_MOVEIN, EXT_BREAKUP, EXT_FAVOUR, EXT_INTRO, EXT_WEEK, EXT_SWEET, EXT_ROMANCE,
       EXT_SNACK, EXT_UNLOCK, EXT_LOCK, EXT_SLEEP, EXT_APOLOGIZE, EXT_INSULT, EXT_TIP, EXT_GIFT };

/* For the three bisexual partner options the player has to match their sex: Monte (fs 51) and Victor
 * (fs 21) for a man, Misty (fs 15) for a woman. At full friendship (9) each talk rolls a 50% chance
 * that they offer themselves; offer_ok is held for the whole conversation so the answer list cannot
 * flicker between frames. Rhonda (fs 26) and Janice (fs 46) have their own offer below: a 50% chance
 * to sleep with any friendly wrestler (4+), whatever the player's sex. */
static int offer_fs = -1, offer_ok, hem_flirt_ok;
static int bi_candidate(const NpcDef *d)
{
    return d && d->fem == 0 &&
           (d->fs == 15 || d->fs == 21 || d->fs == 51);
}
static int bi_offer(const NpcDef *d)
{
    return offer_ok && offer_fs == d->fs && bi_candidate(d) && npc_pts(d) >= 9 && dating < 0;
}
static int sleep_candidate(const NpcDef *d)
{
    return d && (d->fs == 26 || d->fs == 46);       /* Rhonda and Janice */
}
static int sleep_offer(const NpcDef *d)
{
    return offer_ok && offer_fs == d->fs && sleep_candidate(d) && npc_pts(d) >= 4 && dating < 0;
}
static char offer_buf[200];
static const char *bi_offer_line(const NpcDef *d)
{
    if (!bi_offer(d)) return NULL;
    snprintf(offer_buf, sizeof offer_buf, "%s holds your gaze. \"I have thought about it. If you want more than friends, I am saying yes.\"", d->name);
    return offer_buf;
}
static const char *sleep_offer_line(const NpcDef *d)
{
    if (!sleep_offer(d)) return NULL;
    snprintf(offer_buf, sizeof offer_buf, "%s leans close and lowers her voice. \"I have thought about it. If you want to come home with me, I am saying yes.\"", d->name);
    return offer_buf;
}
static const char *hem_flirt_line(void)
{
    if (who_player == C_AUSTIN)
        return "HEMAVATI looks up and smiles like she has waited all day. \"Austin. Sit where I can see you.\"";
    return "HEMAVATI glances up from the bench, then looks again. \"You have a good face for leather.\"";
}
static void talk_begin(const NpcDef *d)
{
    offer_fs = d ? d->fs : -1;
    offer_ok = 0; hem_flirt_ok = 0;
    if (!d) return;
    if (sleep_candidate(d) && npc_pts(d) >= 4 && dating < 0) {
#ifdef WORLD_SLEEP_FORCE
        offer_ok = (WORLD_SLEEP_FORCE) ? 1 : 0;
#else
        offer_ok = rand() & 1;                       /* 50% chance Janice or Rhonda offers */
#endif
    } else if (bi_candidate(d) && npc_pts(d) >= 9 && dating < 0) {
#ifdef WORLD_BI_FORCE
        offer_ok = (WORLD_BI_FORCE) ? 1 : 0;
#else
        offer_ok = rand() & 1;                       /* 50% chance to offer themselves */
#endif
    }
    if (d->fs == 47) {                               /* Hemavati: 80% for Austin, 20% for anyone else */
#ifdef WORLD_HEM_FORCE
        hem_flirt_ok = (WORLD_HEM_FORCE) ? 1 : 0;
#else
        hem_flirt_ok = (rand() % 100) < (who_player == C_AUSTIN ? 80 : 20);
#endif
    }
}

/* ---- how well somebody knows you --------------------------------------------------------------
 * The same person talks differently at each level: a stranger, an acquaintance, a friend, one of their
 * own, the person you are seeing and the person who lives with you. The greeting, the questions offered
 * and the small favours all follow the level, so a friendship that grows is a friendship you can hear. */
static char tier_buf[176];
static int npc_tier(const NpcDef *d)
{
    if (movein >= 0 && movein == (signed char)d->fs) return 5;
    if (dating >= 0 && dating == (signed char)d->fs) return 4;
    int p = npc_pts(d);
    if (p >= 9) return 6;                            /* family: the top level */
    if (p <= -4) return -1;                          /* enemy: enough bad interactions */
    return p >= 7 ? 3 : p >= 4 ? 2 : p >= 1 ? 1 : 0;
}
/* ---- personalities ------------------------------------------------------------------------------
 * Each archetype has its own voice: a greeting for every friendship tier (stranger to family), a reaction
 * to what you say, and a second topic with three answers of its own. The person's own lines, question and
 * replies in town_data.h stay unique; the archetype is the manner they say everything in. */
typedef struct {
    const char *name, *like, *dislike, *meh;
    const char *q2, *o2[3], *r2[3]; signed char fr2[3];
    const char *neg, *t[7];
} Pers;
static const Pers PERS[P_COUNT] = {
    [P_WARM] = { "WARM", "%s warms to that.", "%s looks a little hurt.", "%s listens.",
        "WHO LOOKS AFTER YOU WHEN YOU ARE LOW?", { "I WILL CHECK ON YOU", "YOU LOOK AFTER EVERYONE", "YOU ARE TOO SOFT" },
        { "%s laughs softly. \"Nobody has asked me that in a while. I might take you up on it.\"", "%s nods. \"Somebody has to. It has been me for a long time.\"", "%s's smile stays, but it thins. \"Soft is how I get through the week.\"" }, { 2, 1, -1 },
        "%s does not look up. \"I do not have it in me to be nice to you today.\"",
        { "%s gives you an easy smile. \"Hey. I do not think we have met.\"", "%s looks glad to see you. \"Hey, you. How is it going?\"", "%s waves you over. \"Come sit a minute, if you have one.\"", "%s brightens. \"There is my favourite face in town.\"", "%s forgets the room when you walk up, the way they always do.", "%s has your cup out before you sit. \"Long day? Tell me.\"", "%s takes your coat and pushes you toward the good chair. \"You are family. Sit.\"" } },
    [P_GRUFF] = { "GRUFF", "%s grunts. That is a compliment.", "%s's jaw tightens.", "%s grunts.",
        "YOU ALWAYS THIS QUIET?", { "I LISTEN MORE THAN I TALK", "I DO NOT WASTE WORDS", "YOU FIRST" },
        { "%s almost smiles. \"Good. Most people talk to hear themselves.\"", "%s nods once. \"Fair enough. Neither do I.\"", "%s looks at you flatly. \"You came over here to talk. So talk.\"" }, { 2, 1, -1 },
        "%s does not turn around. \"We are done talking.\"",
        { "%s looks you over once. \"What do you want?\"", "%s gives you a short nod. \"You again. All right.\"", "%s shifts over. \"Make it quick. I am working.\"", "%s grunts. \"You are all right, you know that?\"", "%s's hand finds your shoulder, light and rough.", "%s has two cups out. \"Sit. Do not make me say it twice.\"", "%s points at the chair. \"Family sits. What do you need?\"" } },
    [P_SHARP] = { "SHARP", "%s gives you a sharp nod.", "%s files that away.", "%s weighs it.",
        "DO YOU READ PEOPLE?", { "I READ THE ROOM", "I WATCH HANDS", "I DO NOT HAVE TIME" },
        { "%s tips their head. \"Then you already know I am right.\"", "%s smiles thin. \"Hands do not lie. Good answer.\"", "%s says, \"Then you miss the obvious.\"" }, { 2, 1, -1 },
        "%s's eyes go flat. \"I have your number now. Off you go.\"",
        { "%s glances up, quick and exact. \"You need something?\"", "%s says, \"You. Good. I have a question for you.\"", "%s makes room beside them. \"I like the way you think. Mostly.\"", "%s says your name like it is a private joke. \"Sit down.\"", "%s watches you a second longer than needed.", "%s has the coffee on. \"You are late. I noticed.\"", "%s slides the good chair toward you. \"Family gets the inside information. Sit.\"" } },
    [P_NERVOUS] = { "NERVOUS", "%s relaxes a little.", "%s steps back.", "%s fidgets.",
        "AM I TALKING TOO MUCH?", { "TAKE YOUR TIME", "I LIKE LISTENING", "YEAH, A BIT" },
        { "%s lets out a breath. \"Okay. Okay. Thank you.\"", "%s brightens. \"Really? Most people walk away.\"", "%s goes red and stops talking. Then, quietly, \"Sorry.\"" }, { 2, 1, -1 },
        "%s hunches away from you. \"Please. Not today.\"",
        { "%s looks up like you caught them doing something. \"Oh. Hi. Sorry. Hi.\"", "%s says, \"Oh, hey. I was just thinking about what to say to you.\"", "%s manages a real smile. \"You always come over. I like that.\"", "%s talks faster and laughs at the end of it, easy now.", "%s's hand finds yours and holds on.", "%s has been waiting by the window. \"I did not know when you would be back.\"", "%s saved you a seat and guards it. \"I worried you forgot me.\"" } },
    [P_FLIRTY] = { "FLIRTY", "%s likes that, and does not hide it.", "%s's smile cools.", "%s raises an eyebrow.",
        "DO YOU FLIRT WITH EVERYONE, OR JUST ME?", { "JUST YOU", "I AM BEING POLITE", "YOU STARTED IT" },
        { "%s smiles slow. \"Good answer.\"", "%s snorts. \"Polite. Sure.\"", "%s laughs. \"I did, did I not.\"" }, { 2, -1, 1 },
        "%s looks past you like you are someone else's problem.",
        { "%s looks you up and down, unhurried. \"Well. Hello, stranger.\"", "%s catches your eye across the room and holds it. \"There you are.\"", "%s leans in close enough to be a choice. \"I was getting bored.\"", "%s says something in your ear that makes the room feel smaller.", "%s hooks a finger through your belt loop. \"I was hoping you would come by.\"", "%s is in your shirt and grinning. \"Coffee is on. Kiss first.\"", "%s kisses your cheek and pushes you into a chair. \"Family privileges.\"" } },
    [P_PROUD] = { "PROUD", "%s lifts their chin at that.", "%s does not like being talked down to.", "%s considers it.",
        "DO YOU KNOW WHO I AM?", { "EVERYBODY DOES", "I KNOW YOU", "SOME OF US DO NOT CARE" },
        { "%s preens. \"Then you know what you are getting.\"", "%s softens a fraction. \"Most people just want the photo.\"", "%s's chin comes up. \"Careful. I have a long memory.\"" }, { 2, 1, -2 },
        "%s looks at you like a rejected autograph. \"You may leave.\"",
        { "%s lets you look first. \"Do you know who I am?\"", "%s grants you a nod. \"You are paying attention. Good.\"", "%s stands a little straighter for you. \"You have taste.\"", "%s says, \"You are one of the few people whose opinion I would hear.\"", "%s lets the mask slip for you, and only you.", "%s has kept the good seat empty. \"I was saving this for you.\"", "%s says your name with their own. \"We are blood now. That means something.\"" } },
    [P_CHEERFUL] = { "CHEERFUL", "%s beams at you.", "Even %s's smile drops.", "%s bounces the thought around.",
        "HOW DO YOU STAY SO UPBEAT?", { "BECAUSE I HAVE GOT THIS TOWN", "SOMEBODY HAS TO BE", "I FAKE IT MOST DAYS" },
        { "%s laughs. \"Because the town gives it back. Today it did.\"", "%s says, \"Then today I am doing my job.\"", "%s grins wider. \"Fake it till the card fills up.\"" }, { 2, 2, 1 },
        "%s's smile stays fixed and cold. \"Oh. You.\"",
        { "%s lights up at nothing in particular. \"Hey! Welcome! You need anything?\"", "%s waves big enough for the street to see. \"Look who is back!\"", "%s says, \"You came to the right person. I am always in a good mood.\"", "%s laughs at something you said yesterday, to himself.", "%s's face does a thing it only does for you.", "%s has a plate and a chair waiting. \"Sit down, tell me everything.\"", "%s says, \"You are family now. That is the best news I have had all week.\"" } },
    [P_SLY] = { "SLY", "%s grins like you both got away with something.", "%s's eyes narrow.", "%s tucks the answer away.",
        "WHAT ARE YOU REALLY AFTER?", { "STRAIGHT BUSINESS", "NOTHING YOU WOULD MISS", "A FRIEND" },
        { "%s taps the counter. \"Then we will get along.\"", "%s laughs low. \"I like the way you think.\"", "%s blinks, thrown off script. \"Hunh. That is new.\"" }, { 2, 1, 2 },
        "%s watches you like a marked card. \"I am not interested.\"",
        { "%s checks your hands, then your face. \"What are you after?\"", "%s says, \"You have got a good face for a bad idea. I like that.\"", "%s leans on the counter, easy. \"All right. You are not a cop.\"", "%s says, \"I might have something interesting for you. Later.\"", "%s saves you the good seat where he can watch the door.", "%s slides you a coffee and something extra. \"Do not ask.\"", "%s says, \"Family gets the real price. The real one.\"" } },
    [P_POLITE] = { "POLITE", "%s bows their head, pleased.", "%s stays polite, but the warmth goes.", "%s nods politely.",
        "HOW DO YOU STAY SO HUMBLE?", { "YOU EARN IT", "PEOPLE WATCH YOU", "IT IS A GOOD ACT" },
        { "%s smiles. \"My father used to say that. He was right.\"", "%s looks around the room. \"I know. I try to be worth it.\"", "%s's shoulders straighten. \"It is not an act.\"" }, { 2, 1, -1 },
        "%s inclines his head coldly. \"Good day.\"",
        { "%s sets his glass down. \"Hello. I do not believe we have met properly.\"", "%s shakes your hand with both of his. \"Good to see you again.\"", "%s asks after your day and means it.", "%s says, \"You are my favourite person in this building. Do not tell my father.\"", "%s's hand stays on the small of your back.", "%s pulled out the chair before you walked in.", "%s says, \"You are family. That is the best thing I can say about anyone.\"" } },
    [P_TOUGH] = { "TOUGH", "%s tests your grip, satisfied.", "%s squares up an inch.", "%s takes your measure.",
        "DO YOU SPAR?", { "ANY TIME", "I WOULD LOSE", "ONLY WITH WORDS" },
        { "%s smiles, sharp. \"Good. I need a partner who does not quit.\"", "%s says, \"Then I will go easy. Once.\"", "%s snorts. \"Words are cheap in a ring.\"" }, { 2, 1, -1 },
        "%s stares you down until you look away. \"Not with me, you do not.\"",
        { "%s looks you over, checking your balance. \"You need something?\"", "%s gives you a hard nod. \"You came back. Good.\"", "%s says, \"You have got some spine. Stick around.\"", "%s says, \"You teach me something, I teach you something.\"", "%s's shoulder rests against yours, solid.", "%s has an extra plate out. \"Sit. Eat. Do not argue.\"", "%s says, \"Family stands with family. Even when it is hard.\"" } },
    [P_TALKATIVE] = { "TALKATIVE", "%s lights up and starts to say more.", "%s pauses. That does not happen often.", "%s takes a breath and adds it to the pile.",
        "DO YOU EVER STOP TALKING?", { "KEEP GOING, I AM LISTENING", "I COULD LISTEN ALL DAY", "SOMETIMES YOU COULD STOP" },
        { "%s beams. \"Most people try to get a word in. You do not. I like that.\"", "%s says, \"All day? You are my favourite listener already.\"", "%s stops. Then, quietly, \"All right. I hear you.\"" }, { 2, 2, -2 },
        "%s talks to the wall instead of you. \"No, I have said plenty to that one.\"",
        { "%s starts mid-story. \"...and that is when I found this place. Oh, hello. Pull up.\"", "%s says, \"I was just talking about you. All good things. Some good things.\"", "%s says, \"I will keep it short today. Shorter than usual.\"", "%s saves you the story he thinks you will like best.", "%s tells you the thing he has never told the whole story of.", "%s is already talking from the next room. \"Come in, come in.\"", "%s says, \"You are the one I tell everything to now. Family.\"" } },
    [P_DEADPAN] = { "DEADPAN", "%s almost smiles.", "%s's face does not move. That is the bad sign.", "%s looks at you for a second.",
        "DO YOU FIND ME FUNNY?", { "EVERY TIME", "ONLY WHEN YOU MEAN TO BE", "I CAN NOT TELL" },
        { "%s says, \"Then I am doing better than I thought.\"", "%s answers, \"Good. That is the only time I am funny.\"", "%s shrugs. \"Neither can I. We are even.\"" }, { 2, 1, 0 },
        "%s regards you like a flat tire. \"No.\"",
        { "%s looks up. \"Mm. You are standing in my light.\"", "%s says, \"Oh. It is you. Hello.\"", "%s moves over and does not say anything, which is an invitation.", "%s deadpans something that is almost certainly a joke.", "%s's mouth twitches when you come in. That is a whole smile.", "%s sets your cup down. \"Two sugars. Do not get used to me remembering.\"", "%s says, \"You are family. I will pretend that is not a big deal.\"" } },
    [P_QUIRK] = { "QUIRK", "%s ruffles its feathers, pleased.", "%s clucks at you flatly.", "%s tilts its head.",
        "BAWK BAWK?", { "BAWK", "BAWK BAWK", "BAWK BAWK BAWK" },
        { "The hen approves. That is now a language you both speak.", "The hen does a small dance around your boots.", "The hen answers in three parts. You think you agreed to something." }, { 2, 2, 1 },
        "%s turns its back and pecks the ground with feeling.",
        { "%s stares at your boots. \"Bawk.\"", "%s blinks at you with one eye. \"Bawk.\"", "%s steps closer, head tilting. \"Bawk bawk.\"", "%s leaves a feather in your hand. You did not see the transaction happen.", "%s follows you down the yard, complaining softly.", "%s waits at the gate at seven. It expects you.", "%s guards your boots like family. You feel chosen." } },
};
static const char *pers_greet(const NpcDef *d)
{
    const Pers *ps = &PERS[d->pers % P_COUNT];
    int t = npc_tier(d), w = work_rate(), p = npc_pts(d);
    if (p < 0) { snprintf(tier_buf, sizeof tier_buf, ps->neg, d->name); return tier_buf; }
    if (t < 0) t = 0;
    if (t > 6) t = 6;
    snprintf(tier_buf, sizeof tier_buf, ps->t[t], d->name);
    if (t >= 3) {                                   /* the town has an opinion about your work rate */
        size_t n = strlen(tier_buf);
        if (w >= 7) snprintf(tier_buf + n, sizeof tier_buf - n, " Word is you never stop working.");
        else if (w <= 2) snprintf(tier_buf + n, sizeof tier_buf - n, " They say you have been taking it easy.");
    }
    return tier_buf;
}
/* the line a conversation is on: the level's greeting, then the person's own three lines, then the one
 * extra line they only say to a friend. Enemies get insults; family gets tips and discount hints. */
static const char *talk_line_text(const NpcDef *d)
{
    if (talk_line <= 0) {
        const char *ol = sleep_offer_line(d);
        if (ol) return ol;
        ol = bi_offer_line(d);
        if (ol) return ol;
        if (hem_flirt_ok && d->fs == 47) return hem_flirt_line();
        return pers_greet(d);
    }
    int t = npc_tier(d), p = npc_pts(d);
    if (p < 0) {
        switch (talk_line) {
        case 1: snprintf(offer_buf, sizeof offer_buf, "%s laughs without warmth. \"You have some nerve, walking up to me.\"", d->name); break;
        case 2: snprintf(offer_buf, sizeof offer_buf, "%s says, \"I remember what you said. Do not think I forgot.\"", d->name); break;
        case 3: snprintf(offer_buf, sizeof offer_buf, "%s turns away. \"Go bother somebody who still likes you.\"", d->name); break;
        default: snprintf(offer_buf, sizeof offer_buf, "%s mutters something rude under their breath.", d->name); break;
        }
        return offer_buf;
    }
    if (t >= 6) {
        switch (talk_line) {
        case 1: snprintf(offer_buf, sizeof offer_buf, "%s leans in. \"You are family now. I do not say that to many people.\"", d->name); break;
        case 2: snprintf(offer_buf, sizeof offer_buf, "%s says, \"Ask me for a tip. I will tell you how to get the most out of this town.\"", d->name); break;
        case 3:
            if (d->work >= 0 && d->work < dd->nb)
                snprintf(offer_buf, sizeof offer_buf, "%s says, \"At %s my name still means something. Mention it and you get the family price.\"", d->name, bname(&dd->b[d->work]));
            else
                snprintf(offer_buf, sizeof offer_buf, "%s says, \"I have no shop to get you into, but you are family. That counts for something.\"", d->name);
            break;
        default: snprintf(offer_buf, sizeof offer_buf, "%s says, \"And if anyone gives you trouble, you tell me. Family looks after family.\"", d->name); break;
        }
        return offer_buf;
    }
    if (talk_line >= 4) {
        if (t >= 4) return "They do not fill the silence. Neither do you, and it is comfortable.";
        return d->warm ? d->warm : pers_greet(d);
    }
    if (t >= 2 && d->friend[talk_line - 1]) return d->friend[talk_line - 1];
    return d->lines[talk_line];
}
static int locked_pair(int c) { return c == C_STEVE || c == C_REBECCA; }
static int npc_extra(const NpcDef *d, int k)
{
    /* Every person in the town has their own friendship slot, so every person can be a friend and, if
     * they are the other half, more than a friend. Steve and Rebecca are the one exception: they are
     * together in every story and stay that way. The partner is stored as the friendship slot itself,
     * because the town's ids run out at 255 and several people share one look. */
    if (locked_pair(d->cast)) return EXT_NONE;
    if (dating >= 0 && dating == (signed char)d->fs) {
        if (life_locked()) {                             // Viper's locked-in menu stays short and focused
            if (k == 0) return EXT_ROMANCE;
            if (k == 1) return EXT_SNACK;
            if (k == 2) return EXT_UNLOCK;
            if (k == 3) return EXT_BREAKUP;
            return EXT_NONE;
        }
        int can_move = apartment && movein < 0;
        if (k == 0) return EXT_ROMANCE;                  // TALK ABOUT US: the long conversations
        if (k == 1) return EXT_DATE;
        if (k == 2) return EXT_SWEET;
        if (k == 3) return can_move ? EXT_MOVEIN : EXT_NONE;
        if (k == 4) {                                    // Viper's unique option, once she has moved in
            if (who_player == C_VIPER && movein == (signed char)d->fs && npc_cast_at(d->fs) >= 100) return EXT_LOCK;
            return EXT_NONE;
        }
        if (k == 5) return EXT_BREAKUP;
        return EXT_NONE;
    }
    int p = npc_pts(d);
    int date_ok = dating < 0 && ((d->fem && p >= 2) || bi_offer(d));
    if (k == 0) {
        if (sleep_offer(d)) return EXT_SLEEP;
        if (date_ok) return EXT_DATE;
        return (p >= 3 && p < 9) ? EXT_FAVOUR : EXT_NONE;
    }
    if (k == 1) {
        if (sleep_offer(d)) {
            if (date_ok) return EXT_DATE;
            return (p >= 3 && p < 9) ? EXT_FAVOUR : EXT_NONE;
        }
        return p < 0 ? EXT_APOLOGIZE : EXT_NONE;
    }
    /* the level changes what you can say: a stranger gets an introduction, a close friend gets asked about
     * their week, family gets a tip and a gift, and an enemy gets an apology or an insult. */
    if (k == 2) {
        if (p < 0) return EXT_NONE;
        if (p == 0) return EXT_INTRO;
        if (p >= 9) return EXT_TIP;
        return EXT_NONE;
    }
    if (k == 3) {
        if (p >= 9) return EXT_GIFT;
        if (p >= 5) return EXT_WEEK;
        return EXT_NONE;
    }
    if (k == 4) return p > -9 ? EXT_INSULT : EXT_NONE;
    return EXT_NONE;
}
/* the date: pick a place, pay for it, then three beats with the person's portrait */
const u16 *npc_card_at(int fs);
static int date_place(void)
{
    static const char *const NAME[4] = { "THE DINER", "THE LAKE", "THE CLUB", "THE PARK" };
    static const int COST[4] = { 10, 0, 20, 0 };
    int sel = 0;
    while (1) {
        u16 *fb = ui_back;
        for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(4, 2, 6 + y / 26));
        fill_rect(fb, 0, 0, 256, 26, RGB15(12, 4, 14)); fill_rect(fb, 0, 26, 256, 27, RGB15(29, 23, 7));
        draw_text(fb, font_big_bin, 8, 5, "WHERE TO?", RGB15(31, 26, 8));
        draw_text(fb, font_ui_bin, 8, 32, clock_str(), RGB15(22, 24, 30));
        for (int i = 0; i < 4; i++) {
            int y = 62 + i * 26;
            if (i == sel) fill_rect(fb, 10, y - 4, 246, y + 20, RGB15(24, 18, 4));
            char row[40];
            if (COST[i]) sprintf(row, "%s  $%d", NAME[i], COST[i]); else sprintf(row, "%s  FREE", NAME[i]);
            draw_text(fb, font_big_bin, 16, y, row, money >= COST[i] ? RGB15(31, 31, 31) : RGB15(15, 10, 10));
        }
        draw_text(fb, font_ui_bin, 6, 175, "UP/DOWN: PICK   A: GO   B: NOT TONIGHT", RGB15(20, 21, 27));
        ui_flip(sub);
        while (1) {
            swiWaitForVBlank(); input_scan(); u32 k = keys_down();
            if (k & KEY_UP) { sel = (sel + 3) % 4; sfx(SFX_UI); break; }
            if (k & KEY_DOWN) { sel = (sel + 1) % 4; sfx(SFX_UI); break; }
            if (k & KEY_B) return -1;
            if (k & KEY_A) {
                if (money < COST[sel]) { sfx(SFX_BELL); break; }
                money -= COST[sel]; return sel;
            }
        }
    }
}
static int date_run(const NpcDef *d)
{
    static const char *const PLACE[4] = { "THE DINER", "THE LAKE", "THE CLUB", "THE PARK" };
    static const char *const BEAT[4][3] = {
        { "The diner gives you the booth by the window. Two coffees, one pie, and an hour that goes too fast.",
          "They steal one of your fries and dare you to say something. You do not.",
          "The waitress knows their name and does not charge for the second coffee." },
        { "The lake is flat and grey and the wind takes the first thing you say. You say it again, louder.",
          "You walk the whole shore. They tell you about the town and do not check their phone once.",
          "The light goes down behind the windmill. Neither of you moves for a while." },
        { "The club is loud and they know the doorman. He waves you both past the line.",
          "They dance and you hold the table. When they come back they are out of breath and smiling.",
          "The night bus is late. You wait for it together and let it go past." },
        { "The park is quiet, the path still damp from the sprinklers. They walk beside you and do not hurry.",
          "They point out the duck pond, the old bandstand, the bench with initials carved in it. You sit.",
          "The afternoon gets long and warm. Nobody suggests leaving." },
    };
    int place = date_place();
    if (place < 0) return 0;
    int cid = d->cast;
    const u16 *pp = d->fs ? npc_card_at(d->fs) : (cid >= 100 ? town_portrait(cid - 100) : NULL);
    int s = 0;
    while (s < 3) {
        u16 *fb = ui_back;
        for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(4, 2, 6 + y / 26));
        fill_rect(fb, 0, 0, 256, 26, RGB15(12, 4, 14)); fill_rect(fb, 0, 26, 256, 27, RGB15(29, 23, 7));
        draw_text(fb, font_big_bin, 8, 5, "A NIGHT OUT", RGB15(31, 26, 8));
        draw_text(fb, font_ui_bin, 8, 32, clock_str(), RGB15(22, 24, 30));
        { int pw = text_width(font_ui_bin, PLACE[place]); draw_text(fb, font_ui_bin, 250 - pw, 32, PLACE[place], RGB15(31, 26, 8)); }
        if (pp) for (int yy = 0; yy < 46; yy++) for (int xx = 0; xx < 46; xx++) fb[(60 + yy) * 256 + 12 + xx] = pp[yy * 46 + xx] | BIT(15);
        draw_text(fb, font_big_bin, 66, 46, d->name, RGB15(31, 20, 12));
        wrap_text(fb, 66, 64, 180, BEAT[place][s], 999, RGB15(31, 31, 31));
        draw_text(fb, font_ui_bin, 6, 175, "A: NEXT", RGB15(20, 21, 27));
        ui_flip(sub);
        while (1) {
            swiWaitForVBlank();
            input_scan();
            u32 k = keys_down();
            if (k & KEY_A) break;
            if (k & KEY_B) { s = 2; break; }
        }
        s++;
    }
    sfx(SFX_OK);
    return 1;
}
/* Janice and Rhonda's offer: a short night scene, then she is your partner. No place to pick and no bill. */
static int sleep_run(const NpcDef *d)
{
    static const char *const BEAT[3] = {
        "%s takes your hand and does not let go. \"Not here. Come with me.\"",
        "The door closes. The town gets very far away. She laughs once, close to your ear.",
        "Later, neither of you reaches for the light. The night is easy and warm.",
    };
    const u16 *pp = d->fs ? npc_card_at(d->fs) : NULL;
    int s = 0;
    while (s < 3) {
        u16 *fb = ui_back;
        for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(5, 2, 8 + y / 30));
        fill_rect(fb, 0, 0, 256, 26, RGB15(14, 4, 13)); fill_rect(fb, 0, 26, 256, 27, RGB15(29, 23, 7));
        draw_text(fb, font_big_bin, 8, 5, "A NIGHT TOGETHER", RGB15(31, 26, 8));
        if (pp) for (int yy = 0; yy < 46; yy++) for (int xx = 0; xx < 46; xx++) fb[(60 + yy) * 256 + 12 + xx] = pp[yy * 46 + xx] | BIT(15);
        draw_text(fb, font_big_bin, 66, 46, d->name, RGB15(31, 20, 12));
        char buf[200]; snprintf(buf, sizeof buf, BEAT[s], d->name);
        wrap_text(fb, 66, 64, 180, buf, 999, RGB15(31, 31, 31));
        draw_text(fb, font_ui_bin, 6, 175, "A: NEXT   B: NOT TONIGHT", RGB15(20, 21, 27));
        ui_flip(sub);
        while (1) {
            swiWaitForVBlank(); input_scan(); u32 k = keys_down();
            if (k & KEY_A) break;
            if (k & KEY_B) return 0;
        }
        s++;
    }
    sfx(SFX_OK);
    return 1;
}
/* ---- talking it through: the four long conversations that open once you are seeing someone -----
 * Each topic has a first answer, three things you can say back, and the reply that follows. They
 * stay on the bottom screen with the partner's card, so a relationship is a thing you can hear
 * grow after the first date instead of one more menu row that never changes. */
static const char *romance_talk(const NpcDef *d)
{
    static const char *const TOPIC[4] = {
        "HOW ARE YOU, REALLY?", "WHAT ARE WE?", "WHAT DO YOU WANT NEXT?", "TELL ME SOMETHING TRUE",
    };
    static const char *const ASK[4] = {
        "%s is quiet for a moment. \"Tired. Happy. Both. I did not think I would stay in this town this long.\"",
        "%s turns to face you. \"I do not have a label for it. I know I look for you first in a room.\"",
        "%s thinks about it properly. \"A place with a door that locks. Work that pays. You in the kitchen in the morning.\"",
        "%s looks at the ceiling. \"I have been happier since you walked in. That is the truest thing I know.\"",
    };
    static const char *const PICK[4][3] = {
        { "WHAT KEEPS YOU HERE?", "DO YOU WANT TO TALK ABOUT IT?", "SAME. LET'S DO NOTHING TODAY." },
        { "THAT IS ENOUGH FOR ME", "I WANT THIS TO BE REAL", "I DO NOT KNOW YET" },
        { "A DOOR THAT LOCKS", "I COULD ASK ABOUT A PLACE", "AND A DOG?" },
        { "I HAVE TOO", "I WAS SCARED TO SAY IT", "SAY IT AGAIN" },
    };
    static const char *const ANSWER[4][3] = {
        { "You. %s says it fast, then laughs at how fast it came out. The ring, too. The people. But mostly you.",
          "%s tells you about the long week, the money, the noise that never quite stops. It is not a speech. It is just true.",
          "%s grins. \"Nothing sounds perfect. We can be bored together.\"" },
        { "%s nods slowly. \"Good. I was worried you would want a speech.\"",
          "%s takes your hand. \"It is real. It was real before the coffee even finished.\"",
          "%s does not flinch. \"That is fair. Stay anyway.\"" },
        { "%s laughs. \"Look at us. Big dreams.\"",
          "%s raises an eyebrow. \"You mean it? Then I am picking the sofa.\"",
          "%s says a dog, definitely a dog, and starts listing names." },
        { "%s goes quiet, and then touches your shoulder to theirs. The silence is good.",
          "%s smiles. \"Me too. For a whole week.\"",
          "%s says it again, slower, looking right at you." },
    };
    static const char *const CLOSE[4] = {
        "You talk until the coffee goes cold. Nothing is solved, and everything is easier.",
        "It is not a promise. It is better: two people saying the true thing out loud.",
        "The afternoon plans itself while you talk. A place. A dog. A door that locks.",
        "You stay like that for a while, close, not saying much at all.",
    };
    static char rbuf[200];
    int topic = 0, stage = 0, sel = 0, ans = 0;
    const u16 *pp = d->fs ? npc_card_at(d->fs) : NULL;
    while (1) {
        u16 *fb = ui_back;
        for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(5, 2, 8 + y / 40));
        fill_rect(fb, 0, 0, 256, 24, RGB15(14, 4, 13)); fill_rect(fb, 0, 24, 256, 25, RGB15(29, 23, 7));
        draw_text_c(fb, font_big_bin, 128, 4, "US", RGB15(31, 26, 10));
        if (pp) for (int y = 0; y < 46; y++) for (int x = 0; x < 46; x++) fb[(32 + y) * 256 + 12 + x] = pp[y * 46 + x] | BIT(15);
        draw_text(fb, font_big_bin, 66, 34, d->name, RGB15(31, 22, 24));
        draw_text(fb, font_ui_bin, 66, 52, "YOU ARE SEEING EACH OTHER", RGB15(26, 18, 22));
        if (stage == 0) {
            for (int i = 0; i < 4; i++) {
                int y = 90 + i * 19;
                if (i == sel) fill_rect(fb, 10, y - 3, 246, y + 14, RGB15(24, 12, 4));
                char row[48]; sprintf(row, "%c %s", i == sel ? '>' : ' ', TOPIC[i]);
                draw_text(fb, font_big_bin, 16, y, row, i == sel ? RGB15(31, 28, 12) : RGB15(26, 22, 26));
            }
            draw_text(fb, font_ui_bin, 6, 172, "UP/DOWN: PICK   A: ASK   B: BACK TO THEM", RGB15(20, 21, 27));
        } else if (stage == 1) {
            snprintf(rbuf, sizeof rbuf, ASK[topic], d->name);
            wrap_text(fb, 12, 70, 232, rbuf, 999, RGB15(31, 31, 31));
            for (int i = 0; i < 3; i++) {
                int y = 118 + i * 16;
                if (i == sel) fill_rect(fb, 10, y - 2, 246, y + 13, RGB15(24, 12, 4));
                char row[48]; sprintf(row, "%c %s", i == sel ? '>' : ' ', PICK[topic][i]);
                draw_text(fb, i == sel ? font_big_bin : font_ui_bin, 16, y, row, i == sel ? RGB15(31, 28, 12) : RGB15(26, 22, 26));
            }
            draw_text(fb, font_ui_bin, 6, 172, "UP/DOWN: PICK   A: SAY IT   B: BACK", RGB15(20, 21, 27));
        } else {
            snprintf(rbuf, sizeof rbuf, ANSWER[topic][ans], d->name);
            wrap_text(fb, 12, 72, 232, rbuf, 999, RGB15(31, 31, 31));
            wrap_text(fb, 12, 128, 232, CLOSE[topic], 999, RGB15(24, 26, 31));
            draw_text(fb, font_ui_bin, 6, 172, "A: BACK", RGB15(20, 21, 27));
        }
        ui_flip(sub);
        while (1) {
            swiWaitForVBlank(); input_scan();
            u32 k = keys_down();
            if (stage == 0) {
                if (k & KEY_B) return "You leave the rest unsaid.";
                if (k & KEY_UP) { sel = (sel + 3) % 4; sfx(SFX_UI); break; }
                if (k & KEY_DOWN) { sel = (sel + 1) % 4; sfx(SFX_UI); break; }
                if (k & KEY_A) { topic = sel; sel = 0; stage = 1; sfx(SFX_UI); break; }
            } else if (stage == 1) {
                if (k & KEY_B) { stage = 0; sel = topic; sfx(SFX_UI); break; }
                if (k & KEY_UP) { sel = (sel + 2) % 3; sfx(SFX_UI); break; }
                if (k & KEY_DOWN) { sel = (sel + 1) % 3; sfx(SFX_UI); break; }
                if (k & KEY_A) { ans = sel; stage = 2; sfx(SFX_UI); break; }
            } else {
                if (k & (KEY_A | KEY_B)) { stage = 0; sel = topic; sfx(SFX_UI); break; }
            }
        }
    }
}
static int extra_count(const NpcDef *d)
{
    int n = 0;
    for (int k = 0; k < 8; k++) if (npc_extra(d, k) != EXT_NONE) n++;
    return n;
}
/* the hub has two topics of its own (the person's question and a personality question) plus the life-sim extras */
static int talk_nopt(const NpcDef *d) { int n = 3 + extra_count(d); return n > 8 ? 8 : n; }   /* 3 base topics + extras, max 8 rows */
static const char *pers_q2(const NpcDef *d)
{
    static char q2[72];
    snprintf(q2, sizeof q2, "%s", PERS[d->pers % P_COUNT].q2);
    return q2;
}
static const char *pers_opt2(const NpcDef *d, int i)
{
    if (i < 0 || i > 2) return "";
    return PERS[d->pers % P_COUNT].o2[i];
}
static const char *pers_reply2(const NpcDef *d, int i)
{
    static char r2[160];
    if (i < 0 || i > 2) return "";
    snprintf(r2, sizeof r2, PERS[d->pers % P_COUNT].r2[i], d->name);
    return r2;
}
/* The extra answers are numbered by the order they are offered, not by their key: the tier options are
 * sparse (a stranger has INTRO, a close friend has WEEK), so a missing key must not leave a blank row. */
static int extra_at(const NpcDef *d, int idx)
{
    for (int k = 0; k < 8; k++) {
        int e = npc_extra(d, k);
        if (e == EXT_NONE) continue;
        if (idx-- == 0) return e;
    }
    return EXT_NONE;
}
/* A family member's tip is about the thing they know best: their workplace, or the ring if they wrestle. */
static const char *family_tip(const NpcDef *d)
{
    int room = -1;
    if (d->work >= 0 && d->work < dd->nb && dd->b[d->work].kind == K_ROOM) room = dd->b[d->work].arg;
    (void)room;
    const char *t = "Talk to everyone and watch the FRIEND meter. Every answer moves how they see you.";
    snprintf(offer_buf, sizeof offer_buf, "TIP: %s", t);
    return offer_buf;
}
static const char *extra_opt_text(const NpcDef *d, int e)
{
    switch (e) {
    case EXT_DATE:
        if (dating == (signed char)d->fs) return "TAKE THEM OUT AGAIN";
        return bi_candidate(d) ? "ACCEPT THEIR OFFER" : "ASK THEM OUT";
    case EXT_MOVEIN: return "ASK THEM TO MOVE IN";
    case EXT_BREAKUP: return "END IT";
    case EXT_FAVOUR: return "ASK A SMALL FAVOUR";
    case EXT_INTRO: return "WHO ARE YOU?";
    case EXT_WEEK: return "HOW IS YOUR WEEK GOING?";
    case EXT_SWEET: return "SAY SOMETHING SWEET";
    case EXT_ROMANCE: return "TALK ABOUT US";
    case EXT_SNACK: return "GIVE HER SNACKS";
    case EXT_UNLOCK: return "UNLOCK THE DOOR";
    case EXT_LOCK: return "LOCK HER IN THE HOUSE";
    case EXT_SLEEP: return "ACCEPT HER OFFER";
    case EXT_APOLOGIZE: return "APOLOGIZE";
    case EXT_INSULT: return "INSULT THEM";
    case EXT_TIP: return "ASK FOR A TIP";
    case EXT_GIFT: return "ACCEPT A GIFT";
    default: return "";
    }
}
/* the always-there progression topic: what the ritual needs next, and where the clubs are on this block */
static const char *talk_hint_reply(const NpcDef *d)
{
    static char hb[380];
    if (world_ending == 1) { snprintf(hb, sizeof hb, "%s says: The tapes are ash. The block sleeps. The curse was a story people told to sell dubs.", d->name); return hb; }
    if (world_ending == 2) { snprintf(hb, sizeof hb, "%s says: The city still buys. Prices are doubled and the crews are awake. The hustle goes on.", d->name); return hb; }
    int m = street_story_master(), n = econ_masters_count();
    const char *prog, *where;
    char pb[112];
    if (m < 0) prog = "All eight tapes are cut. Go to the RIVERSIDE WAREHOUSE in Riverside and open the last door.";
    else if (ec_sample_val > 0) prog = "You have a sample on the deck. Walk to the TAPE LAB door and press it.";
    else if (ec_cursed > 0 || ec_plain > 0) prog = "You have dubs to sell. Take them to a corner buyer.";
    else if (m == 0 && n == 0) {
        snprintf(pb, sizeof pb, "Start with a producer: %s holds TAPE 1 in %s. Drop him, then hold R on the body.", MASTERS[0].prod, DIST[MASTERS[0].dist].name);
        prog = pb;
    } else {
        snprintf(pb, sizeof pb, "TAPE %d is with %s in %s. Drop him, then hold R on the body.", n + 1, MASTERS[m].prod, DIST[MASTERS[m].dist].name);
        prog = pb;
    }
    switch (cur) {
    case 1: where = "THE PALOMINO is the red club east. DICE HOUSE is west. TAPE ROOM is north-west."; break;
    case 2: where = "JUKE JOINT is the purple club south-east of the crossing. RALEIGH TAPES is north-east."; break;
    case 3: where = "POKER ROOM is west and RIVER MARKET east on the south side. HYDE PARK TAPES is north. Riverside is west."; break;
    case 4: where = "FOUR CORNERS GARAGE is north-west. WHITEHAVEN TAPES is north-east and FOUR CORNERS MART is south-west."; break;
    case 5: where = "RIVERSIDE WAREHOUSE is the north-west corner. RIVER DOCKS is north-east. The road east goes to Hyde Park."; break;
    case 6: where = "THE PYRAMID is the arena ahead. Record near the fence for the PYRAMID HUM. TINI waits out front."; break;
    default: where = "CRYSTAL PALACE is the pink club on the north-west corner. TAPE LAB is south-west."; break;
    }
    {
        int sh = street_club_shows();
        char cl[110];
        if (sh == 7) snprintf(cl, sizeof cl, "All three clubs played. The club crowds are ready for the warehouse.");
        else {
            const char *next = !(sh & 1) ? "CRYSTAL PALACE" : !(sh & 2) ? "THE PALOMINO" : "JUKE JOINT";
            snprintf(cl, sizeof cl, "SHOW NIGHTS %d/3 done: play a set at %s for money, FEAR and a lead to the next master.",
                     ((sh & 1) ? 1 : 0) + ((sh & 2) ? 1 : 0) + ((sh & 4) ? 1 : 0), next);
        }
        snprintf(hb, sizeof hb, "%s says: %s %s %s", d->name, prog, where, cl);
    }
    return hb;
}
/* hub rows: 0 = the person's own question, 1 = the personality question, 2 = WHAT NEXT?, 3.. = the life-sim extras */
static const char *hub_opt_text(const NpcDef *d, int i)
{
    if (i == 0) return d->q ? d->q : "";
    if (i == 1) return pers_q2(d);
    if (i == 2) return "WHAT NEXT?";
    return extra_opt_text(d, extra_at(d, i - 3));
}
static const char *main_reply(const NpcDef *d, int i)
{
    if (d->fs == 47 && hem_flirt_ok && who_player == C_AUSTIN) {
        static const char *const HEM_A[3] = {
            "So she does, and takes her time. \"Stand there,\" she says. \"Let me see the leather on your arm.\"",
            "She says not yet, then tilts her head. \"But if you win one, I will make it fit you myself.\"",
            "She laughs. \"I only make them,\" she says. Then, quieter: \"Though I could be persuaded.\"",
        };
        return HEM_A[i];
    }
    return d->reply[i] ? d->reply[i] : "";
}
static void talk_apply_main(const NpcDef *d, int i)
{
    talk_delta = 0; talk_buf[0] = 0;
    if (i < 0 || i > 2) return;
    if (talk_mask & 1) { strcpy(talk_buf, "You already went over that. They wait to see what else you have."); return; }
    talk_mask |= 1;
    int before = npc_pts(d);
    snprintf(talk_buf, sizeof talk_buf, "%s", main_reply(d, i));
    npc_pts_set(d, before + d->fr[i]);
    talk_delta = npc_pts(d) - before;
}
static void talk_apply_second(const NpcDef *d, int i)
{
    talk_delta = 0; talk_buf[0] = 0;
    if (i < 0 || i > 2) return;
    if (talk_mask & 2) { strcpy(talk_buf, "You already asked them that. They smile and wait."); return; }
    talk_mask |= 2;
    const Pers *ps = &PERS[d->pers % P_COUNT];
    int before = npc_pts(d);
    snprintf(talk_buf, sizeof talk_buf, "%s", pers_reply2(d, i));
    npc_pts_set(d, before + ps->fr2[i]);
    talk_delta = npc_pts(d) - before;
}
static const char *pers_react_text(const NpcDef *d, int delta)
{
    static char react[128];
    const Pers *ps = &PERS[d->pers % P_COUNT];
    const char *f = delta > 0 ? ps->like : delta < 0 ? ps->dislike : ps->meh;
    char body[96];
    snprintf(body, sizeof body, f, d->name);
    if (delta) snprintf(react, sizeof react, "[%s %+d]", body, delta);
    else snprintf(react, sizeof react, "[%s]", body);
    return react;
}
static void talk_apply_extra(const NpcDef *d, int e)
{
    int before = npc_pts(d);
    talk_buf[0] = 0;
    switch (e) {
    case EXT_DATE:
        if (!date_run(d)) { strcpy(talk_buf, "Not tonight, then."); break; }
        lock_clear(); morning_reset();
        dating = d->fs;
        if (d->love) lover = d->love;
        npc_pts_set(d, npc_pts(d) + 2);
        life_say("A DATE IS ON THE BOOKS.");
        snprintf(talk_buf, sizeof talk_buf, "%s says yes. One date on the books.", d->name);
        break;
    case EXT_SLEEP:
        if (!sleep_run(d)) { strcpy(talk_buf, "You back out. She shrugs and turns away."); break; }
        lock_clear(); morning_reset();
        dating = d->fs;
        if (d->love) lover = d->love;
        npc_pts_set(d, npc_pts(d) + 2);
        life_say("A NIGHT TOGETHER. SHE IS YOUR PARTNER.");
        snprintf(talk_buf, sizeof talk_buf, "%s takes your hand. The night belongs to the two of you.", d->name);
        break;
    case EXT_APOLOGIZE:
        npc_pts_set(d, npc_pts(d) + 2);
        if (npc_pts(d) < 0) snprintf(talk_buf, sizeof talk_buf, "You say sorry. %s listens, but does not forgive you yet.", d->name);
        else snprintf(talk_buf, sizeof talk_buf, "You say sorry, and mean it. %s lets the anger go.", d->name);
        break;
    case EXT_INSULT:
        npc_pts_set(d, npc_pts(d) - 3);
        sfx(SFX_BELL);
        if (npc_pts(d) <= -4) snprintf(talk_buf, sizeof talk_buf, "You say it. %s goes cold. You have made an enemy.", d->name);
        else snprintf(talk_buf, sizeof talk_buf, "%s's face hardens. \"Say that again and we are done.\"", d->name);
        break;
    case EXT_TIP:
        snprintf(talk_buf, sizeof talk_buf, "%s", family_tip(d));
        break;
    case EXT_GIFT:
        if (club_num & CLUB_FAMILY_GIFT) {
            strcpy(talk_buf, "You already got your gift today. Family does not mean endless.");
        } else {
            club_num |= (u8)CLUB_FAMILY_GIFT;
            money += 120;
            sfx(SFX_COIN);
            snprintf(talk_buf, sizeof talk_buf, "%s presses a valuable gift into your hand: $120. \"Family looks after family.\"", d->name);
        }
        break;
    case EXT_MOVEIN:
        movein = d->fs; npc_pts_set(d, npc_pts(d) + 1);
        snprintf(talk_buf, sizeof talk_buf, "%s brings a box up the stairs and puts it by your sofa. It is official.", d->name);
        break;
    case EXT_LOCK:
        if (who_player == C_VIPER && movein == (signed char)d->fs && dating == (signed char)d->fs && npc_cast_at(d->fs) >= 100) {
            club_num = (u8)((club_num & ~CLUB_SNACK_MASK) | CLUB_LOCKED);
            sfx(SFX_OK);
            snprintf(talk_buf, sizeof talk_buf, "You turn the key. %s stays inside, hidden from the town. Bring snacks or she will leave.", d->name);
        }
        break;
    case EXT_SNACK:
        if (life_locked()) {
            life_snack_give(); sfx(SFX_OK);
            snprintf(talk_buf, sizeof talk_buf, "You hand %s a bag of snacks. She takes it and stops counting the days.", d->name);
        }
        break;
    case EXT_UNLOCK:
        if (life_locked()) {
            life_unlock(); sfx(SFX_OK);
            snprintf(talk_buf, sizeof talk_buf, "You unlock the door. %s can go out again, and she knows it.", d->name);
        }
        break;
    case EXT_BREAKUP:
        lock_clear(); morning_reset();
        if (dating == (signed char)d->fs) dating = -1;
        if (movein == (signed char)d->fs) movein = -1;
        npc_pts_set(d, npc_pts(d) - 2);
        snprintf(talk_buf, sizeof talk_buf, "%s says okay, and means it, and that is somehow worse.", d->name);
        break;
    case EXT_FAVOUR: {
        int pay = npc_pts(d) >= 6 ? 50 : 25;       // a close friend digs deeper
        money += pay;
        npc_pts_set(d, npc_pts(d) - 1);            // a favour costs a little of the friendship, so it is not free money
        snprintf(talk_buf, sizeof talk_buf, "%s digs out $%d and says do not make it weird.", d->name, pay);
        break; }
    case EXT_INTRO:
        npc_pts_set(d, npc_pts(d) + 1);
        snprintf(talk_buf, sizeof talk_buf, "%s tells you the short version: who they are, what they do, and one thing they would rather forget. It is a start.", d->name);
        break;
    case EXT_WEEK:
        npc_pts_set(d, npc_pts(d) + 1);
        if (work_rate() >= 7) snprintf(talk_buf, sizeof talk_buf, "%s says they have heard about your shifts and your matches, and that the town notices people who work.", d->name);
        else if (work_rate() <= 2) snprintf(talk_buf, sizeof talk_buf, "%s says nobody has seen much of you at work. They say it kindly. It still lands.", d->name);
        else snprintf(talk_buf, sizeof talk_buf, "%s says their week was long, and asks about yours, and listens to the answer.", d->name);
        break;
    case EXT_SWEET:
        npc_pts_set(d, npc_pts(d) + 1);
        snprintf(talk_buf, sizeof talk_buf, "You say something soft and true and a little stupid. %s holds it for a second before answering.", d->name);
        break;
    case EXT_ROMANCE:
        npc_pts_set(d, npc_pts(d) + 1);
        snprintf(talk_buf, sizeof talk_buf, "%s", romance_talk(d));
        break;
    default: break;
    }
    if (!talk_buf[0]) strcpy(talk_buf, "Nothing comes of it.");
    talk_delta = npc_pts(d) - before;
}
static const char *talk_reply_text(const NpcDef *d)
{
    static char full[520];
    if (!talk_buf[0]) return "";
    snprintf(full, sizeof full, "%s  %s", talk_buf, pers_react_text(d, talk_delta));
    return full;
}
/* A saved partner id is either a wrestler or one of the three women of Ponyville, whose ids are past the cast table.
 * The cast table answers for the wrestlers; the three lovers get their names here. */
const char *person_name(int id)
{
    if (id == 105) return "JANICE";
    if (id == 106) return "HEMAVATI";
    if (id == 107) return "MARIAH";
    return "A NEIGHBOUR";
}
/* ---- the town's own people, found by their friendship slot ---------------------------------------
 * A partner is stored as a friendship slot because it is the only number that is unique to one person
 * in the whole town. These helpers turn that slot back into a name, an id, a body or a portrait, so
 * the phone, the match, the flat and the morning after all agree about who you are seeing. */
static const NpcDef *npc_by_fs(int fs)
{
    if (fs <= 0) return NULL;
    for (int d = 0; d < NDIST; d++)
        for (int i = 0; i < DIST[d].nn; i++)
            if (DIST[d].n[i].fs == fs) return &DIST[d].n[i];
    return NULL;
}
int npc_cast_at(int fs) { const NpcDef *d = npc_by_fs(fs); return d ? d->cast : -1; }
const char *npc_name_at(int fs) { const NpcDef *d = npc_by_fs(fs); return d ? d->name : "SOMEONE"; }
int npc_town_look_at(int fs) { const NpcDef *d = npc_by_fs(fs); return d && d->cast >= 100 ? (d->looki ? d->looki - 1 : d->cast - 100) : -1; }
int npc_fs_of_cast(int cast)
{
    for (int d = 0; d < NDIST; d++)
        for (int i = 0; i < DIST[d].nn; i++)
            if (DIST[d].n[i].cast == (u8)cast) return DIST[d].n[i].fs;
    return -1;
}
const u16 *npc_card_at(int fs)
{
    const NpcDef *d = npc_by_fs(fs);
    if (!d) return NULL;
    return town_portrait(npc_town_look_at(fs));
}
/* ---- the club's dates ------------------------------------------------------------------------
 * A dancer's number buys one night out. The date is the town's own date scene, which asks where to go
 * and plays three beats with her picture, and it ends with her as your partner, so the next morning is
 * the one where you wake up beside somebody. */
int life_take_out(int fs)
{
    int cast = npc_cast_at(fs);
    if (cast < 0) return 0;
    NpcDef t; memset(&t, 0, sizeof t);
    t.cast = (u8)cast; t.name = npc_name_at(fs); t.fs = (u8)fs;
    if (!date_run(&t)) return 0;
    lock_clear(); morning_reset();
    dating = (signed char)fs;
    life_say("A DATE IS ON THE BOOKS.");
    game_save();
    return 1;
}
/* Where the next morning happens: your own flat if you rent one, otherwise the partner's place. */
int life_partner_home(void)
{
    if (dating < 0) return -1;
    int hr = life_home_room();
    if (hr >= 0) return hr;                                  /* your place, with the things you bought */
    if (movein >= 0) return 16;
    if (npc_cast_at(dating) == 105) return 15;               /* Janice's front room */
    return 20;                                               /* a house on the street */
}
/* The jewelry on the dresser: one present a day, and the person you are seeing likes it. */
int life_gift(void)
{
    if (dating < 0 || lover_gift) return 0;
    for (int d = 0; d < NDIST; d++)
        for (int i = 0; i < DIST[d].nn; i++)
            if (DIST[d].n[i].fs == (u8)dating) {
                npc_pts_set(&DIST[d].n[i], npc_pts(&DIST[d].n[i]) + 1);
                lover_gift = 1; game_save(); return 1;
            }
    return 0;
}

/* The wobbly picture: each line of the phone is copied across by a little, a few lines are darker and the
 * whole thing breathes. It is the old set with a bad aerial, not a filter over the game. */
static void wobble_fb(u16 *fb)
{
    static u16 row[256];                      /* one line at a time: no second screen in memory */
    for (int y = 0; y < 192; y++) {
        int off = (int)(sinf(y * 0.19f + frame * 0.21f) * 5.0f + sinf(frame * 0.06f) * 2.0f);
        memcpy(row, fb + y * 256, sizeof row);
        for (int x = 0; x < 256; x++) {
            int sx = x + off; if (sx < 0) sx = 0; if (sx > 255) sx = 255;
            u16 c = row[sx];
            if ((y & 3) == 0) c = ((c >> 1) & 0x3DEF) | BIT(15);        /* a dark scan line */
            fb[y * 256 + x] = c;
        }
    }
}

/* the corner store and record shop interiors live in shops.c (shop_run); the TAPE LAB is studio.c (studio_run) */
/* GTA-style station logo popup: slides in when you get in the car or turn the dial */
static void station_pop_draw(u16 *fb)
{
    const char *nm = station == 0 ? "K-BLK 97.1" : station == 1 ? "SIGIL TAPE 108.9" : "RADIO OFF";
    const char *sub = station == 0 ? "THE BLOCK RADIO" : station == 1 ? studio_track_name() : "WINDOW DOWN";
    int slide = pop_t > 92 ? (pop_t - 92) * 12 : 0;
    int x0 = 8 - slide, y0 = 32, w = 240;
    fill_rect(fb, x0, y0, x0 + w, y0 + 46, RGB15(1, 1, 3));
    fill_rect(fb, x0, y0, x0 + w, y0 + 1, RGB15(29, 23, 7)); fill_rect(fb, x0, y0 + 45, x0 + w, y0 + 46, RGB15(29, 23, 7));
    fill_rect(fb, x0, y0, x0 + 1, y0 + 46, RGB15(29, 23, 7)); fill_rect(fb, x0 + w - 1, y0, x0 + w, y0 + 46, RGB15(29, 23, 7));
    fill_rect(fb, x0 + 8, y0 + 7, x0 + 12, y0 + 11, ((frame >> 4) & 1) ? RGB15(31, 6, 6) : RGB15(12, 4, 4));
    draw_text(fb, font_ui_bin, x0 + 16, y0 + 5, "ON AIR", RGB15(31, 10, 10));
    draw_text(fb, font_ui_bin, x0 + w - 8 - text_width(font_ui_bin, "97.1 FM"), y0 + 5, "97.1 FM", RGB15(22, 23, 28));
    fill_rect(fb, x0 + 8, y0 + 15, x0 + w - 8, y0 + 16, RGB15(20, 15, 5));
    draw_text_fit(fb, font_big_bin, x0 + w / 2, y0 + 16, nm, RGB15(31, 26, 8), w - 16);
    draw_text_fit(fb, font_ui_bin, x0 + w / 2, y0 + 33, sub, RGB15(24, 25, 31), w - 16);
}
/* the district title card: gold name slams in from the left over VHS tracking bars */
static void dcard_draw(u16 *fb)
{
    int d = dcard_d >= 0 && dcard_d < NDIST ? dcard_d : 0;
    const District *ds = &DIST[d];
    if (dcard_t > 154) { fill_rect(fb, 0, 0, 256, 192, RGB15(31, 31, 31)); return; }
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3 + y / 64, 2, 5 + y / 32));
    for (int i = 0; i < 10; i++) { int y = (int)((frame * 23 + i * 59) % 188); fill_rect(fb, 0, y, 256, y + 1, RGB15(9, 7, 12)); }
    fill_rect(fb, 0, 0, 256, 24, RGB15(8, 3, 10)); fill_rect(fb, 0, 24, 256, 26, RGB15(29, 23, 7));
    draw_text(fb, font_ui_bin, 8, 6, ((frame >> 4) & 1) ? "PLAY >" : "PLAY  ", RGB15(31, 10, 12));
    draw_text(fb, font_ui_bin, 176, 6, "SIDE A  SP", RGB15(24, 25, 31));
    draw_text(fb, font_ui_bin, 10, 34, "NOW PLAYING", RGB15(31, 26, 8));
    draw_text(fb, font_ui_bin, 92, 34, "K-BLK 97.1  THE BLOCK RADIO", RGB15(31, 31, 31));
    fill_rect(fb, 10, 46, 246, 47, RGB15(29, 23, 7));
    int slide = dcard_t > 126 ? (dcard_t - 126) * 7 : 0;
    draw_text(fb, font_big_bin, 13 - slide, 65, ds->name, RGB15(0, 0, 0));
    draw_text(fb, font_big_bin, 12 - slide, 64, ds->name, RGB15(31, 26, 8));
    fill_rect(fb, 12 - slide, 82, 244 - slide, 84, RGB15(29, 23, 7));
    draw_text_fit(fb, font_ui_bin, 128, 96, "NORTH MEMPHIS 1997  -  K-BLK 97.1", RGB15(22, 23, 28), 236);
    for (int y = 128; y < 162; y += 8) fill_rect(fb, 12, y, 244, y + 1, RGB15(7, 5, 10));
    fill_rect(fb, 0, 168, 256, 192, RGB15(2, 2, 5)); fill_rect(fb, 0, 168, 256, 170, RGB15(29, 23, 7));
    int el = 160 - dcard_t; if (el < 0) el = 0;
    char tb[40]; snprintf(tb, sizeof tb, "PLAY >  SP %02d:%02d:%02d", el / 60, el / 30, (el * 2) % 60);
    draw_text(fb, font_ui_bin, 8, 176, tb, RGB15(31, 26, 8));
    draw_text(fb, font_ui_bin, 206, 176, "97.1 FM", RGB15(22, 23, 28));
}

static void world_status_draw(u16 *fb)
{
    char b[64];
    fill_rect(fb, 0, 0, 256, 36, RGB15(2, 2, 5));
    fill_rect(fb, 0, 36, 256, 37, RGB15(29, 23, 7));
    draw_text_fit(fb, font_ui_bin, 58, 4, dd->name, RGB15(31, 26, 8), 104);
    snprintf(b, sizeof b, "DAY %d  %02d:%02d", day_no, clock_min / 60, clock_min % 60);
    draw_text(fb, font_ui_bin, 112, 4, b, RGB15(22, 23, 28));
    snprintf(b, sizeof b, "$%d", money);
    draw_text(fb, font_ui_bin, 250 - text_width(font_ui_bin, b), 4, b, RGB15(31, 26, 8));
    draw_text(fb, font_ui_bin, 6, 14, "HP", RGB15(28, 28, 31));
    fill_rect(fb, 22, 15, 78, 21, RGB15(10, 10, 14));
    int hp = street_hp(), mh = street_maxhp_val(); if (mh < 1) mh = 1;
    int w = hp * 56 / mh; if (w < 1) w = 1; if (w > 56) w = 56;
    fill_rect(fb, 22, 15, 22 + w, 21, hp < 35 ? RGB15(30, 8, 8) : (hp < 65 ? RGB15(30, 22, 6) : RGB15(10, 28, 14)));
    street_weapon_status(b, sizeof b);
    draw_text_fit(fb, font_ui_bin, 125, 14, b, RGB15(31, 26, 8), 82);
    snprintf(b, sizeof b, "M %d/8", econ_masters_count());
    draw_text_fit(fb, font_ui_bin, 190, 14, b, RGB15(24, 25, 31), 44);
    for (int i = 0; i < 5; i++) {
        int sx = 230 + (i & 1) * 8, sy = 14 + (i >> 1) * 4;
        fill_rect(fb, sx, sy, sx + 5, sy + 3, i < ec_heat ? RGB15(31, 26, 8) : RGB15(12, 12, 17));
    }
    draw_text(fb, font_ui_bin, 6, 25, "FEAR", RGB15(31, 14, 20));
    int fear = ec_fear[cur];
    for (int i = 0; i < 5; i++) {
        fill_rect(fb, 36 + i * 9, 26, 42 + i * 9, 31, RGB15(9, 9, 13));
        if (i < fear) fill_rect(fb, 37 + i * 9, 27, 41 + i * 9, 30, RGB15(31, 10 + i * 3, 8));
    }
    draw_text(fb, font_ui_bin, 84, 25, station == 0 ? "K-BLK" : station == 1 ? "SIGIL" : "OFF", RGB15(20, 21, 27));
    snprintf(b, sizeof b, "PLAIN %d  CURSED %d", ec_plain, ec_cursed);
    draw_text_fit(fb, font_ui_bin, 190, 25, b, RGB15(24, 25, 31), 120);
}

static void world_bottom_draw(u16 *fb)
{
    char b[96], p[72];
    fill_rect(fb, 0, 148, 256, 192, RGB15(2, 2, 5));
    fill_rect(fb, 0, 148, 256, 149, RGB15(29, 23, 7));
    int active = street_job_active();
    if (active) {
        int st = street_story_step(), m = street_story_master();
        if (st == 1) snprintf(b, sizeof b, "FIRST JOB 2/4: HOLD R ON THE FRESH BODY");
        else if (st == 2) snprintf(b, sizeof b, "FIRST JOB 3/4: PRESS THE DUB AT THE TAPE LAB");
        else if (st == 3) snprintf(b, sizeof b, "FIRST JOB 4/4: SELL IT AT A CORNER BUYER");
        else if (m >= 0) snprintf(b, sizeof b, "FIRST JOB 1/4: TAKE DOWN %s IN %s", MASTERS[m].prod, DIST[MASTERS[m].dist].name);
        else snprintf(b, sizeof b, "FIRST JOB 1/4: FIND A PRODUCER");
        draw_text_fit(fb, font_ui_bin, 128, 153, b, RGB15(31, 26, 8), 244);
    } else if (world_ending == 1) draw_text_fit(fb, font_ui_bin, 128, 153, "THE TAPES BURNED. THE BLOCK SLEEPS.", RGB15(22, 26, 31), 244);
    else if (world_ending == 2) draw_text_fit(fb, font_ui_bin, 128, 153, "THE HUSTLE KEEPS. PRICES ARE DOUBLE.", RGB15(31, 18, 8), 244);
    else if (street_story_step() == 4) draw_text_fit(fb, font_ui_bin, 128, 153, "ALL 8 TAPES. GO TO RIVERSIDE WAREHOUSE.", RGB15(31, 12, 18), 244);
    else {
        int m = street_story_master(), n = econ_masters_count();
        if (m >= 0 && MASTERS[m].dist == cur) snprintf(b, sizeof b, "TAPE %d/8: KILL %s", n + 1, MASTERS[m].shortn);
        else if (m >= 0) snprintf(b, sizeof b, "TAPE %d/8: GO TO %s", n + 1, DIST[MASTERS[m].dist].name);
        else snprintf(b, sizeof b, "TAPE %d/8: HUNT THE PRODUCERS", n + 1);
        draw_text_fit(fb, font_ui_bin, 128, 153, b, RGB15(31, 26, 8), 244);
    }
    p[0] = 0;
    if (in_car) {
        int kmh = (int)(fabsf(car.speed) * 216.0f);
        snprintf(p, sizeof p, "SPEED %d KMH  %d MPH", kmh, (kmh * 10 + 8) / 16);
    } else if (world_near_hooker >= 0) hooker_prompt_text(p, sizeof p);
    else if (world_near_dice >= 0) snprintf(p, sizeof p, "A: ROLL THE BONES $10");
    else if (world_near_npc >= 0) snprintf(p, sizeof p, "A: TALK TO %s", N[world_near_npc].d->name);
    else if (near_tcar >= 0) snprintf(p, sizeof p, tcar[near_tcar].parked ? "A: TAKE THE PARKED CAR" : "A: JACK THE CAR");
    else if (near_car) snprintf(p, sizeof p, "A: DRIVE THE REGAL");
    else if (street_near_body() >= 0) snprintf(p, sizeof p, "HOLD R: RECORD THE SAMPLE");
    if (p[0]) draw_text_fit(fb, font_ui_bin, 128, 167, p, RGB15(31, 28, 12), 244);
    else if (in_car) draw_text_fit(fb, font_ui_bin, 128, 167, "SELECT: HORN  L: RADIO  R: FIRE  A: OUT", RGB15(24, 25, 31), 244);
    else draw_text_fit(fb, font_ui_bin, 128, 167, "A: USE  B: RUN  R: FIRE  L: GUN  X: RELOAD", RGB15(20, 21, 27), 244);
    if (life_note_t > 0) { snprintf(b, sizeof b, "MSG  %s", life_note); draw_text_fit(fb, font_ui_bin, 128, 181, b, RGB15(31, 31, 31), 244); }
    else if (job_retry_t > 0) draw_text_fit(fb, font_ui_bin, 128, 181, "TRY AGAIN. KEEP THE STEP. NO FINE.", RGB15(31, 26, 8), 244);
    else if (active) draw_text_fit(fb, font_ui_bin, 128, 181, "FOLLOW THE GOLD MARKER. THE JOB WAITS.", RGB15(20, 21, 27), 244);
    else {
        int n2 = sprintf(b, "THE STREETS ARE QUIET");
        if (rain_now()) n2 += sprintf(b + n2, "  RAIN");
        if (movein >= 0) n2 += sprintf(b + n2, "  +%s", npc_name_at(movein));
        else if (dating >= 0) n2 += sprintf(b + n2, "  %s", npc_name_at(dating));
        draw_text_fit(fb, font_ui_bin, 128, 181, b, RGB15(26, 27, 31), 244);
    }
}

static void phone_draw(float px, float pz, float pyaw)
{
    u16 *fb = ui_back;
    if (phone_base_dist != cur) phone_static();
    else { u32 *d = (u32 *)fb; const u32 *s = (const u32 *)phone_base; for (int i = 0; i < 256 * 192 / 2; i++) d[i] = s[i]; }
    /* the full-screen cards own the bottom screen: skip the radar and HUD work while one is up */
    if (street_overlay()) { street_overlay_draw(fb); ui_flip(sub); return; }
    if (dcard_t > 0) { dcard_draw(fb); ui_flip(sub); return; }
    world_status_draw(fb);
    for (int i = 0; i < nn; i++) { if (!npc_out(N[i].d)) continue; int x = MX(N[i].x), y = MY(N[i].z); fill_rect(fb, x - 1, y - 1, x + 2, y + 2, N[i].d->cast < 100 ? RGB15(31, 26, 6) : RGB15(24, 24, 28)); }
    int x = MX(px), y = MY(pz);
    fill_rect(fb, x - 2, y - 2, x + 3, y + 3, RGB15(8, 20, 31));
    int fx = x + (int)(sinf(pyaw / 57.3f) * 6), fy = y + (int)(cosf(pyaw / 57.3f) * 4);
    fill_rect(fb, fx - 1, fy - 1, fx + 1, fy + 1, RGB15(31, 31, 31));
    fill_rect(fb, MX(car.x) - 1, MY(car.z) - 1, MX(car.x) + 2, MY(car.z) + 2, RGB15(28, 8, 8));     /* your car */
    for (int i = 0; i < 2; i++) if (tcar[i].on) fill_rect(fb, MX(tcar[i].x) - 1, MY(tcar[i].z) - 1, MX(tcar[i].x) + 1, MY(tcar[i].z) + 1, tcar[i].parked ? RGB15(18, 20, 26) : RGB15(24, 22, 14));
    street_map_draw(fb, cur);
    for (int i = 0; i < dd->nb; i++) {                 /* clean venue labels on the map */
        const Bldg *mb = &dd->b[i];
        const char *nm = bname_map(mb);
        int maxw = 50, tw = text_width(font_ui_bin, nm), lw = tw > maxw ? maxw : tw;
        int lx = MX((mb->x0 + mb->x1) * 0.5f), ly = MY((mb->z0 + mb->z1) * 0.5f) - 8;
        if (lx < lw / 2 + 4) lx = lw / 2 + 4; if (lx > 252 - lw / 2) lx = 252 - lw / 2;
        if (ly < 48) ly = 48; if (ly > 132) ly = 132;
        u16 lc = mb->kind == K_ROOM ? RGB15(31, 16, 24) : mb->kind == K_GAMBLE ? RGB15(14, 28, 18) : mb->kind == K_FINAL ? RGB15(31, 10, 8) : mb->kind == K_STUDIO ? RGB15(31, 26, 8) : RGB15(22, 23, 28);
        draw_text_fit(fb, font_ui_bin, lx, ly, nm, lc, maxw);
    }
    if (street_hit_mark() > 0) {                      /* crisp hit marker when a round lands */
        u16 hc = RGB15(31, 31, 31);
        fill_rect(fb, 120, 86, 124, 88, hc); fill_rect(fb, 132, 86, 136, 88, hc);
        fill_rect(fb, 120, 96, 124, 98, hc); fill_rect(fb, 132, 96, 136, 98, hc);
    }
    if (obj_kind > 0) {                                /* GTA-style waypoint blip: a blinking ring */
        int ox = MX(obj_x), oy = MY(obj_z);
        if (ox < 9) ox = 9; if (ox > 247) ox = 247; if (oy < 44) oy = 44; if (oy > 138) oy = 138;
        int rr = ((frame >> 4) & 1) ? 2 : 1;
        u16 oc = obj_kind == OBJ_SELL ? RGB15(10, 28, 12) : (obj_kind == OBJ_PRESS ? RGB15(31, 18, 6) : (obj_kind == OBJ_RECORD ? RGB15(31, 5, 12) : (obj_kind == OBJ_FINAL ? RGB15(31, 10, 6) : RGB15(31, 26, 8))));
        fill_rect(fb, ox - rr, oy - rr, ox + rr + 1, oy + rr + 1, oc);
        fill_rect(fb, ox - 1, oy - 1, ox + 2, oy + 2, RGB15(2, 2, 5));
    }
    if (cop_on) {                                      /* the MPD squad car on the radar, red and blue */
        int bx = MX(cop_x), by = MY(cop_z);
        if (bx < 9) bx = 9; if (bx > 247) bx = 247; if (by < 44) by = 44; if (by > 138) by = 138;
        fill_rect(fb, bx - 2, by - 2, bx + 2, by + 2, ((frame >> 3) & 1) ? RGB15(8, 14, 31) : RGB15(31, 6, 6));
    }
    int tbox = (talk_npc >= 0 && (talk_stage == TS_HUB || talk_stage == TS_ASK || talk_stage == TS_ASK2)) ? 84 : 108;
    if (talk_npc >= 0 || prompt_door >= 0 || prompt_exit >= 0) { fill_rect(fb, 4, tbox, 252, 168, RGB15(1, 1, 3)); fill_rect(fb, 4, tbox, 252, tbox + 1, RGB15(29, 23, 7)); }
    if (talk_npc >= 0 && (talk_stage == TS_HUB || talk_stage == TS_ASK || talk_stage == TS_ASK2)) {
        const NpcDef *d = N[talk_npc].d;
        /* the portrait sits on the right, so the name, the question and every answer have the left side to
         * themselves: the hub can have eight rows (two topics plus six extras), so it uses the tight layout. */
        int n = talk_stage == TS_HUB ? talk_nopt(d) : 3;
        int tight = n > 4;
        const char *qtext = talk_stage == TS_HUB ? "WHAT DO YOU SAY?" : talk_stage == TS_ASK ? (d->q ? d->q : "") : pers_q2(d);
        draw_text(fb, tight ? font_ui_bin : font_big_bin, 10, 86, d->name, RGB15(31, 26, 8));
        if (d->love || d->fs) { char hb[16]; draw_text(fb, font_ui_bin, 150, 87, friend_label(d, hb, sizeof hb), RGB15(31, 14, 20)); }
        if (tight) draw_text(fb, font_ui_bin, 10, 97, qtext, RGB15(24, 25, 31));
        else wrap_text(fb, 10, 100, 190, qtext, 999, RGB15(24, 25, 31));
        int oy = tight ? (n > 6 ? 110 : 108) : 118, dy = tight ? (n > 6 ? 8 : 9) : 11;
        for (int i = 0; i < n; i++) {
            int y = oy + i * dy;
            if (i == talk_sel) fill_rect(fb, 8, y - 1, 248, y + dy - 2, RGB15(20, 16, 4));
            const char *ot = talk_stage == TS_HUB ? hub_opt_text(d, i) : talk_stage == TS_ASK ? (d->opt[i] ? d->opt[i] : "") : pers_opt2(d, i);
            char lb[64]; snprintf(lb, sizeof lb, "%c %s", i == talk_sel ? '>' : ' ', ot);
            draw_text(fb, font_ui_bin, 10, y, lb, i == talk_sel ? RGB15(31, 28, 12) : RGB15(22, 23, 28));
        }
        draw_text(fb, font_ui_bin, 6, 181, talk_stage == TS_HUB ? "UP/DOWN: PICK   A: ASK   B: WALK AWAY" : "UP/DOWN: PICK   A: SAY IT   B: BACK", RGB15(20, 21, 27));
    } else if (talk_npc >= 0) {
        const NpcDef *d = N[talk_npc].d; int tx = 10;
        const char *line = talk_stage == TS_REPLY ? talk_reply_text(d) : talk_line_text(d);
        draw_text(fb, font_big_bin, tx, 111, d->name, RGB15(31, 26, 8));
        if (d->love || d->fs) { char hb[16]; draw_text(fb, font_ui_bin, 186, 114, friend_label(d, hb, sizeof hb), RGB15(31, 14, 20)); }
        wrap_text(fb, tx, talk_stage == TS_REPLY ? 127 : 131, 246 - tx - 10, line, talk_chars, RGB15(31, 31, 31));
        draw_text(fb, font_ui_bin, 6, 181, "A: NEXT   B: WALK AWAY", RGB15(20, 21, 27));
    } else if (prompt_door >= 0) {
        const Bldg *bd = &dd->b[prompt_door];
        const char *dtxt = bd->kind == K_STUDIO ? (!strcmp(bd->name, "TAPE LAB") ? "THE TAPE LAB. MUSIC ROOM AND PRESS DESK." : "THE STUDIO. OPEN ALL NIGHT.")
                        : bd->kind == K_ROOM ? (bd->arg == 13 ? "THE PALOMINO. STRIPPERS, POLE, STAGE TIPS AND A PRIVATE ROOM." : "LIVE NIGHT CLUB. DANCERS, DRINKS AND A CROWD THAT BUYS DUBS.")
                        : bd->kind == K_GAMBLE ? (bd->arg == 0 ? "BACK-ROOM DICE GAME. $10 A ROLL." : "BACK-ROOM POKER GAME. $10 A HAND.")
                        : bd->kind == K_FINAL ? (world_ending ? "THE RIVERSIDE WAREHOUSE. THE LAST PRESSING IS OVER." : ec_masters == 0xff ? (street_club_shows() == 7 ? "THE RIVERSIDE WAREHOUSE. THE CLUB CROWDS ARE HERE. THE FINAL NIGHT IS WAITING." : "THE RIVERSIDE WAREHOUSE. THE FINAL NIGHT IS WAITING. SHOW NIGHTS FILL THE ROOM.") : "THE RIVERSIDE WAREHOUSE. EIGHT TAPES OPEN THE DOOR.")
                        : "COUNTER OPEN ALL NIGHT. SELL DUBS OR BUY GEAR.";
        draw_text_fit(fb, font_big_bin, 128, 111, bname(bd), RGB15(31, 26, 8), 240);
        wrap_text(fb, 10, 131, 236, dtxt, 999, RGB15(31, 31, 31));
        draw_text(fb, font_ui_bin, 6, 181, "A: ENTER   B: BACK", RGB15(20, 21, 27));
    } else if (show_msg_t > 0) {                              /* back out of the curtain with the purse */
        fill_rect(fb, 4, 108, 252, 168, RGB15(1, 1, 3)); fill_rect(fb, 4, 108, 252, 109, RGB15(29, 23, 7));
        draw_text_c(fb, font_big_bin, 128, 126, show_msg, RGB15(31, 26, 8));
        draw_text_c(fb, font_ui_bin, 128, 148, show_sub, RGB15(31, 31, 31));
    } else if (prompt_exit >= 0) {
        const Exit *ex = &dd->e[prompt_exit];
        int locked = ex->need && !unlocks[ex->need - 1];
        draw_text(fb, font_big_bin, 10, 111, ex->label, RGB15(31, 26, 8));
        wrap_text(fb, 10, 131, 236, locked ? "A padlock and a chain. The gate opens for the farmer who finished his story." : ex->msg, 999, RGB15(31, 31, 31));
        draw_text(fb, font_ui_bin, 6, 181, (ex->to == 255 || locked) ? "B: BACK" : "A: GO   B: BACK", RGB15(20, 21, 27));
    } else {
        world_bottom_draw(fb);
    }
    if (payout_t > 0) street_payout_draw(fb);
    if (job_retry_t > 0 && talk_npc < 0 && prompt_door < 0 && prompt_exit < 0) {
        fill_rect(fb, 44, 128, 212, 144, RGB15(5, 3, 1)); fill_rect(fb, 44, 128, 212, 129, RGB15(31, 24, 8));
        draw_text_c(fb, font_ui_bin, 128, 134, "TRY AGAIN. KEEP THE STEP.", RGB15(31, 26, 8));
    }
    if (pop_t > 0) station_pop_draw(fb);
    if (drunk_level() == 2) wobble_fb(fb);
    ui_flip(sub);
}

static int blocked(float x, float z)
{
    if (x < -38.5f || x > 38.5f || z < -38.5f || z > 38.5f) return 1;
    for (int i = 0; i < dd->nb; i++) { const Bldg *b = &dd->b[i]; if (x > b->x0 - 0.4f && x < b->x1 + 0.4f && z > b->z0 - 0.4f && z < b->z1 + 0.4f) return 1; }
    /* road ends that are closed are real walls, not invisible gaps or loops */
    if (cur == 0 && x > 36.0f && z > -4.2f && z < 4.2f) return 1;                       /* Smokey east road shut */
    if (cur == 1) {
        if (z > 34.0f && x > -4.4f && x < 4.4f) return 1;                              /* Frayser south end shut */
        if ((x < -36.0f || x > 36.0f) && z > 5.0f && z < 9.0f) return 1;              /* Frayser cross street ends */
    }
    if (cur == 2) {
        if (z < -34.0f && x > -4.4f && x < 4.4f) return 1;                             /* Raleigh north end shut */
        if ((x < -36.0f || x > 36.0f) && z > 5.0f && z < 9.0f) return 1;              /* Raleigh cross street ends */
    }
    if (cur == 3) {
        if (z < -28.0f) return 1;                                                      /* Wolf River */
    }
    if (cur == 4) {
        if (z > 36.0f && x > -4.4f && x < 4.4f) return 1;                              /* Four Corners south end shut */
        if ((x < -36.0f || x > 36.0f) && z > -4.4f && z < 4.4f) return 1;              /* Four Corners east/west ends shut */
    }
    if (cur == 5) {
        if (x < -36.0f && z > -4.4f && z < 4.4f) return 1;                             /* Riverside west end shut */
    }
    if (cur == 6) {
        if (z < -13.4f) return 1;                                                     /* Pyramid arena wall and back lot shut */
        if ((x < -34.0f || x > 34.0f) && z > -14.0f && z < 14.0f) return 1;            /* Pyramid lot fence */
        if (z > 14.0f && (x < -7.0f || x > 7.0f)) return 1;                           /* Pyramid south fence line */
    }
    return 0;
}

/* oriented-box overlap for cars; half-length hl, half-width hw, angle in degrees */
static int obb_hit(float ax, float az, float aa, float bx, float bz, float ba, float ahl, float ahw, float bhl, float bhw)
{
    float sa = sinf(aa / 57.3f), ca = cosf(aa / 57.3f), sb = sinf(ba / 57.3f), cb = cosf(ba / 57.3f);
    float dx = bx - ax, dz = bz - az;
    float axes[4][2] = { { sa, ca }, { ca, -sa }, { sb, cb }, { cb, -sb } };
    for (int k = 0; k < 4; k++) {
        float nx = axes[k][0], nz = axes[k][1];
        float ra = ahl * fabsf(nx * sa + nz * ca) + ahw * fabsf(nx * ca - nz * sa);
        float rb = bhl * fabsf(nx * sb + nz * cb) + bhw * fabsf(nx * cb - nz * sb);
        if (fabsf(dx * nx + dz * nz) > ra + rb) return 0;
    }
    return 1;
}
/* is point (x,z) inside a car body with room for the player's shoulders? */
static int car_at(float cx, float cz, float ca, float x, float z)
{
    float s = sinf(ca / 57.3f), c = cosf(ca / 57.3f);
    float dx = x - cx, dz = z - cz;
    float lf = dx * s + dz * c, lr = dx * c - dz * s;
    return fabsf(lf) < 2.10f + 0.28f && fabsf(lr) < 0.95f + 0.28f;
}
static int foot_car_blocked(float x, float z)
{
    if (!in_car && car_at(car.x, car.z, car.a, x, z)) return 1;
    for (int i = 0; i < 2; i++) if (tcar[i].on && car_at(tcar[i].x, tcar[i].z, tcar[i].a, x, z)) return 1;
    return 0;
}

// ---------------------------------------------------------------- the Regal (the block's own 80s land yacht, in these units)
// The car is 4.2 long and 1.9 wide; car_free tests its four corners, so a wall stops the body, not a point in the middle.
static int car_free(float x, float z, float a)
{
    float s = sinf(a / 57.3f), c = cosf(a / 57.3f);
    float hl = CAR_CLASS[car_kind].hl, hw = CAR_CLASS[car_kind].hw;
    for (int i = -1; i <= 1; i += 2) for (int j = -1; j <= 1; j += 2) {
        float wx = x + s * (hl - 0.14f) * i - c * (hw - 0.05f) * j, wz = z + c * (hl - 0.14f) * i + s * (hw - 0.05f) * j;
        if (blocked(wx, wz)) return 0;
    }
    for (int i = 0; i < 2; i++) if (tcar[i].on &&
        obb_hit(x, z, a, tcar[i].x, tcar[i].z, tcar[i].a, hl, hw, CAR_CLASS[tcar_kind[i]].hl, CAR_CLASS[tcar_kind[i]].hw)) return 0;
    return 1;
}
/* A person in the road: the car knocks them down and hurts them. Over 40 mph they also remember the plate, so the
 * friendship drops. The body takes speed off the car, so a hit is felt at the wheel too. */
static void car_hit_people(void)
{
    float sp = fabsf(car.speed);
    if (!in_car || sp < 0.05f) return;
    int mph = (int)(sp * 216.0f / 1.609f);
    street_car_hit(car.x, car.z, car.speed);           /* GTA: the crew goes down under the wheels too */
    for (int i = 0; i < nn; i++) {
        Npc *n = &N[i];
        if (n->down || !npc_out(n->d)) continue;
        float dx = n->x - car.x, dz = n->z - car.z;
        if (dx * dx + dz * dz > 1.7f) continue;            /* the reach of the bonnet and the wings */
        n->down = 240; n->hurt = 1; n->speed = 0; n->hx = n->x; n->hz = n->z;
        n->yaw = car.a + 90;                               /* he goes over the bonnet, not through it */
        sfx(SFX_HIT);
        if (mph > 40 && n->d->fs) npc_pts_set(n->d, npc_pts(n->d) - 3);
        street_heat_add(1);                                /* GTA rule: a witness calls the MPD */
        if (street_heat() >= 5) life_say("YOU RAN SOMEONE DOWN. THE WHOLE BLOCK SAW IT.");
        else if (mph > 40 && n->d->fs) life_say("YOU HIT SOMEONE AT OVER 40 MPH. WITNESSES CALLED THE MPD.");
        else life_say("YOU KNOCKED SOMEONE DOWN. WITNESSES CALLED THE MPD.");
        car.speed *= 0.55f;
    }
}
static void crash_feedback(void)
{
    if (crash_t <= 0) { crash_t = 14; sfx(SFX_SLAM); }
    car.speed *= -0.20f;
}
static void car_step(float gas, float brake, float steer)
{
    const CarClass *cc = &CAR_CLASS[car_kind];
    int wob = drunk_level() == 2;
    if (wob) {                                                     /* past eight drinks the wheel pulls */
        steer += sinf(frame * 0.17f) * 1.1f + sinf(frame * 0.043f) * 0.6f;
        if (gas) gas *= 0.55f;
    }
    if (gas) car.speed += car.speed < 0 ? cc->brake : cc->accel;
    if (brake) car.speed -= car.speed > 0 ? cc->brake : 0.022f;      // the brake is also reverse
    if (!gas && !brake) car.speed *= 0.985f;
    float top = econ_has(EC_GEAR_CAR) ? cc->top_car : cc->top_light;
    if (car.speed > (wob ? 0.20f : top)) car.speed = wob ? 0.20f : top;
    if (car.speed < -0.10f) car.speed = -0.10f;
    float grip = fabsf(car.speed) > 0.12f ? 1.0f : fabsf(car.speed) / 0.12f;   // no turning on the spot
    if (car.speed < 0) grip = -grip;
    car.a += steer * cc->steer * grip;
    body_roll += ((-steer * (fabsf(car.speed) > 0.12f ? 3.2f : 0.0f)) - body_roll) * 0.18f;   /* lean into the turn */
    float nx = car.x + sinf(car.a / 57.3f) * car.speed, nz = car.z + cosf(car.a / 57.3f) * car.speed;
    int hit = 0;
    if (car_free(nx, car.z, car.a)) car.x = nx; else { crash_feedback(); hit = 1; }
    if (car_free(car.x, nz, car.a)) car.z = nz; else { if (!hit) crash_feedback(); }
}
static void car_park(void) { car.x = ROAD[cur].carx; car.z = ROAD[cur].carz; car.a = ROAD[cur].cara; car.speed = 0; car_col = 0; car_kind = 0; }
/* step out of the car on the driver's side (A exit and the MPD pull-out both use this) */
static void leave_car(float *px, float *pz)
{
    in_car = 0; car.speed = 0;
    float sx2 = car.x + cosf(car.a / 57.3f) * 1.7f, sz2 = car.z - sinf(car.a / 57.3f) * 1.7f;
    if (!blocked(sx2, sz2) && !foot_car_blocked(sx2, sz2)) { *px = sx2; *pz = sz2; } else { *px = car.x; *pz = car.z; }
    near_car = 1; near_tcar = -1;
}
/* the pickup in the save block (street.h): x and z in half metres (s8), heading / 2. Only written when the
 * block says the gang and car bytes are there (byte 40); a loaded spot is put back after car_park in world_run. */
static int car_pend; static float car_px, car_pz, car_pa;
static int car_s8(float v) { int q = (int)(v * 2.0f + (v < 0 ? -0.5f : 0.5f)); return q < -128 ? -128 : q > 127 ? 127 : q; }
void world_car_save(u8 out[STREET_SAVE_BYTES])
{
    if (!out[STREET_EXT_AT]) return;
    out[STREET_CAR_OFF + 0] = (u8)(s8)car_s8(car.x);
    out[STREET_CAR_OFF + 1] = (u8)(s8)car_s8(car.z);
    float a = car.a; while (a < 0) a += 360; while (a >= 360) a -= 360;
    out[STREET_CAR_OFF + 2] = (u8)((int)(a * 0.5f) & 0xff);
}
void world_car_load(const u8 in[STREET_SAVE_BYTES])
{
    car_pend = 0;
    if (!in[STREET_EXT_AT]) return;
    car_px = (s8)in[STREET_CAR_OFF + 0] / 2.0f;
    car_pz = (s8)in[STREET_CAR_OFF + 1] / 2.0f;
    car_pa = (float)in[STREET_CAR_OFF + 2] * 2.0f;
    car_pend = 1;
}
// View-cone test in the ground plane: (dx, dz) from the camera, forward (fx, fz), rad = object radius.
static int in_view(float dx, float dz, float fx, float fz, float rad)
{
    float fwd = dx * fx + dz * fz;
    if (fwd < -rad) return 0;
    float lat = dz * fx - dx * fz; if (lat < 0) lat = -lat;
    return lat <= (fwd > 0 ? fwd * 0.65f : 0.0f) + rad + 1.0f;
}
/* The block's car: a boxy 80s American coupe (a Regal-style land yacht), NOT the wrestling game's red pickup.
 * Black-cherry paint, a tan landau vinyl roof, chrome bumpers and grille, gold pinstripe and wire hubcaps,
 * tinted glass, wide whitewall tyres. Front is +z. Same 4.2 x 1.9 m footprint, so the collision is unchanged. */
static void car_draw(void)
{
    int pk = car_col; if (pk < 0 || pk > 4) pk = 0;
    const int BODY_R = CAR_PAL[pk][0], BODY_G = CAR_PAL[pk][1], BODY_B = CAR_PAL[pk][2];   // paint 0 = black cherry
    const int TAN_R = 176, TAN_G = 150, TAN_B = 112;          // landau roof
    const int CHR_R = 196, CHR_G = 200, CHR_B = 208;          // chrome
    const int GLD_R = 214, GLD_G = 170, GLD_B = 60;           // gold trim
    const int GLS_R = 28, GLS_G = 46, GLS_B = 58;             // tinted glass
    glPushMatrix();
    glTranslatef(car.x * SC, 0, car.z * SC);
    glRotateY(car.a);
    glRotateZ(body_roll);
    if (car_kind == 1) glScalef(0.95f, 0.86f, 0.88f);
    else if (car_kind == 2) glScalef(1.05f, 1.30f, 1.08f);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
    glBindTexture(0, 0);
    /* lower body, rocker and long hood / short deck */
    box(-0.92f, 0.24f, -2.06f, 0.92f, 0.36f, 2.06f, 34, 10, 14);              // dark rocker
    box(-0.92f, 0.34f, -2.10f, 0.92f, 0.84f, 2.10f, BODY_R, BODY_G, BODY_B);   // main body
    box(-0.88f, 0.84f, 0.64f, 0.88f, 0.92f, 2.06f, BODY_R, BODY_G, BODY_B);    // hood
    box(-0.88f, 0.84f, -2.08f, 0.88f, 0.96f, -1.12f, BODY_R, BODY_G, BODY_B);  // trunk lid
    /* chrome bumpers front and rear */
    box(-0.98f, 0.38f, 2.08f, 0.98f, 0.58f, 2.24f, CHR_R, CHR_G, CHR_B);
    box(-0.98f, 0.38f, -2.24f, 0.98f, 0.58f, -2.08f, CHR_R, CHR_G, CHR_B);
    /* grille: chrome frame with dark slots, rectangular headlights and amber corners */
    box(-0.58f, 0.60f, 2.06f, 0.58f, 0.86f, 2.12f, CHR_R, CHR_G, CHR_B);
    box(-0.50f, 0.64f, 2.12f, 0.50f, 0.82f, 2.14f, 26, 24, 28);
    for (int i = -2; i <= 2; i++) { float x = i * 0.17f; box(x - 0.02f, 0.65f, 2.14f, x + 0.02f, 0.81f, 2.15f, CHR_R, CHR_G, CHR_B); }
    box(-0.90f, 0.64f, 2.06f, -0.60f, 0.82f, 2.13f, 250, 240, 190);            // headlights
    box(0.60f, 0.64f, 2.06f, 0.90f, 0.82f, 2.13f, 250, 240, 190);
    box(-0.94f, 0.46f, 2.05f, -0.84f, 0.62f, 2.12f, 232, 140, 44);             // amber corner lamps
    box(0.84f, 0.46f, 2.05f, 0.94f, 0.62f, 2.12f, 232, 140, 44);
    /* rear: full-width red tail lamps, chrome strip, plate */
    box(-0.88f, 0.62f, -2.14f, -0.30f, 0.84f, -2.08f, 200, 22, 24);
    box(0.30f, 0.62f, -2.14f, 0.88f, 0.84f, -2.08f, 200, 22, 24);
    box(-0.30f, 0.68f, -2.13f, 0.30f, 0.78f, -2.09f, CHR_R, CHR_G, CHR_B);
    box(-0.22f, 0.42f, -2.26f, 0.22f, 0.56f, -2.24f, 232, 224, 180);           // plate
    /* cabin, tan landau roof, tinted glass and pillars */
    box(-0.84f, 0.92f, -1.26f, 0.84f, 1.60f, 0.80f, BODY_R, BODY_G, BODY_B);
    box(-0.80f, 1.60f, -1.20f, 0.80f, 1.72f, 0.62f, TAN_R, TAN_G, TAN_B);      // vinyl roof
    box(-0.82f, 1.48f, -1.24f, 0.82f, 1.60f, 0.66f, TAN_R, TAN_G, TAN_B);
    box(-0.74f, 0.98f, 0.72f, 0.74f, 1.56f, 0.84f, GLS_R, GLS_G, GLS_B);       // windscreen
    box(-0.72f, 1.00f, -1.32f, 0.72f, 1.54f, -1.20f, GLS_R, GLS_G, GLS_B);     // rear glass
    box(-0.88f, 1.00f, -1.10f, -0.84f, 1.52f, 0.58f, GLS_R, GLS_G, GLS_B);     // side glass
    box(0.84f, 1.00f, -1.10f, 0.88f, 1.52f, 0.58f, GLS_R, GLS_G, GLS_B);
    box(-0.89f, 0.96f, -0.30f, -0.83f, 1.60f, -0.16f, BODY_R, BODY_G, BODY_B);// B pillars
    box(0.83f, 0.96f, -0.30f, 0.89f, 1.60f, -0.16f, BODY_R, BODY_G, BODY_B);
    /* gold pinstripe and door handles */
    box(-0.935f, 0.78f, -2.00f, -0.915f, 0.82f, 2.00f, GLD_R, GLD_G, GLD_B);
    box(0.915f, 0.78f, -2.00f, 0.935f, 0.82f, 2.00f, GLD_R, GLD_G, GLD_B);
    box(-0.94f, 0.88f, -0.08f, -0.86f, 0.92f, 0.08f, CHR_R, CHR_G, CHR_B);
    box(0.86f, 0.88f, -0.08f, 0.94f, 0.92f, 0.08f, CHR_R, CHR_G, CHR_B);
    box(-0.05f, 0.92f, 2.00f, 0.05f, 0.96f, 2.08f, GLD_R, GLD_G, GLD_B);       // hood ornament
    /* tyres with gold wire hubcaps */
    for (int i = -1; i <= 1; i += 2) for (int j = -1; j <= 1; j += 2) {
        float wx0 = i > 0 ? 0.70f : -1.00f, wz0 = j > 0 ? 1.18f : -1.78f;
        box(wx0, 0, wz0, wx0 + 0.30f, 0.50f, wz0 + 0.60f, 24, 24, 26);
        float hx0 = i > 0 ? 0.99f : -1.04f;
        box(hx0, 0.13f, wz0 + 0.12f, hx0 + 0.05f, 0.38f, wz0 + 0.48f, GLD_R, GLD_G, GLD_B);
    }
    if (crash_t > 0) {                                         /* crash sparks flash at the bumper */
        int fl = (frame >> 1) & 1;
        box(-0.92f, 0.52f, 2.05f, -0.62f, 0.72f, 2.16f, fl ? 255 : 240, fl ? 214 : 150, 70);
        box(0.62f, 0.52f, 2.05f, 0.92f, 0.72f, 2.16f, fl ? 240 : 255, fl ? 150 : 214, 70);
        box(-0.14f, 0.58f, 2.02f, 0.14f, 0.82f, 2.22f, 255, 242, 170);
    }
    glPopMatrix(1);
}
static void foot_cops_update(float px, float pz)
{
    if (in_car || world_ending == 1) { fc_on = 0; return; }
    if (street_heat() < 3) { fc_on = 0; return; }
    if (!fc_on) {
        fc_on = 1; fc_t = 0; fc_shoot_t = 70; fc_bust_cd = 0;
        for (int k = 0; k < 2; k++) {
            float sx = (k ? 1.0f : -1.0f) * 7.0f, sz = (k ? -4.0f : 5.0f);
            fc_x[k] = px + sx; fc_z[k] = pz + sz;
            if (fc_x[k] < -30) fc_x[k] = -30; if (fc_x[k] > 30) fc_x[k] = 30;
            if (fc_z[k] < -30) fc_z[k] = -30; if (fc_z[k] > 30) fc_z[k] = 30;
            if (blocked(fc_x[k], fc_z[k])) { fc_x[k] = px; fc_z[k] = pz + (k ? -4.0f : 4.0f); }
            fc_a[k] = 180.0f;
        }
        life_say("FOOT PATROL! LOSE THE STARS OR GET BUSTED.");
        sfx(SFX_SIREN);
    }
    fc_t++;
    if (fc_bust_cd > 0) fc_bust_cd--;
    if (fc_shoot_t > 0) fc_shoot_t--;
    int close = 0;
    for (int k = 0; k < 2; k++) {
        float dx = px - fc_x[k], dz = pz - fc_z[k], dd = sqrtf(dx * dx + dz * dz);
        if (dd > 0.05f) {
            fc_a[k] = atan2f(dx, dz) * 57.3f;
            if (dd > 1.25f) {
                float sp = 0.070f, nx = fc_x[k] + dx / dd * sp, nz = fc_z[k] + dz / dd * sp;
                if (!blocked(nx, fc_z[k])) fc_x[k] = nx;
                if (!blocked(fc_x[k], nz)) fc_z[k] = nz;
            } else close = 1;
        }
        if (dd < 13.0f && fc_shoot_t <= 0) {
            fc_shoot_t = 65 + (rand() & 31); sfx(SFX_GUN); street_hurt(4);
            if ((frame & 63) == 0) life_say("FOOT PATROL IS FIRING. RUN OR LOSE THE STARS.");
        }
    }
    if (close && fc_bust_cd <= 0) {
        if (street_cop_stop()) { life_say("FOOT PATROL BUSTED YOU."); fc_on = 0; }
        else fc_bust_cd = 120;
    }
    if (street_heat() < 3) fc_on = 0;
    else if (fc_t > 1500) { fc_on = 0; fc_t = 0; }
}
static void foot_cops_draw(void)
{
    if (!fc_on) return;
    for (int k = 0; k < 2; k++) {
        glPushMatrix();
        glTranslatef(fc_x[k] * SC, 0, fc_z[k] * SC);
        glRotateY(fc_a[k]);
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(27));
        glBindTexture(0, 0);
        float bob = sinf(frame * 0.25f + k * 1.7f) * 0.04f;
        box(-0.18f, 0.02f + bob, -0.10f, -0.03f, 0.72f, 0.12f, 12, 14, 24);
        box(0.03f, 0.02f - bob, -0.10f, 0.18f, 0.72f, 0.12f, 12, 14, 24);
        box(-0.22f, 0.70f, -0.14f, 0.22f, 1.32f, 0.16f, 24, 46, 132);
        box(-0.22f, 1.08f, -0.15f, 0.22f, 1.20f, 0.17f, 220, 182, 62);
        box(-0.13f, 1.32f, -0.12f, 0.13f, 1.60f, 0.12f, 150, 104, 70);
        box(-0.16f, 1.55f, -0.15f, 0.16f, 1.68f, 0.15f, 20, 30, 72);
        glPopMatrix(1);
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
    }
}
static void cop_draw(void)
{
    if (!cop_on) return;
    float x = cop_x, z = cop_z, a = cop_a;
    glPushMatrix();
    glTranslatef(x * SC, 0, z * SC);
    glRotateY(a);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(25));
    glBindTexture(0, 0);
    box(-0.92f, 0.30f, -2.05f, 0.92f, 0.86f, 2.05f, 226, 226, 220);        // white squad car
    box(-0.98f, 0.40f, 2.05f, 0.98f, 0.58f, 2.18f, 40, 40, 46);
    box(-0.98f, 0.40f, -2.18f, 0.98f, 0.58f, -2.05f, 40, 40, 46);
    box(-0.935f, 0.62f, -2.06f, 0.935f, 0.80f, 2.06f, 36, 74, 150);         // blue stripe
    box(-0.94f, 0.52f, -2.06f, 0.94f, 0.60f, 2.06f, 214, 176, 60);          // gold stripe
    box(-0.84f, 0.86f, -1.25f, 0.84f, 1.56f, 0.72f, 226, 226, 220);
    box(-0.74f, 1.00f, 0.68f, 0.74f, 1.50f, 0.78f, 34, 52, 64);
    box(-0.72f, 1.02f, -1.30f, 0.72f, 1.48f, -1.22f, 34, 52, 64);
    box(-0.86f, 1.02f, -1.08f, -0.82f, 1.46f, 0.55f, 34, 52, 64);
    box(0.82f, 1.02f, -1.08f, 0.86f, 1.46f, 0.55f, 34, 52, 64);
    { int fl = (frame >> 3) & 1;                                           // light bar
      box(-0.72f, 1.56f, -0.12f, -0.06f, 1.68f, 0.12f, fl ? 250 : 110, 30, 34);
      box(0.06f, 1.56f, -0.12f, 0.72f, 1.68f, 0.12f, 30, 60, fl ? 110 : 250); }
    for (int i = -1; i <= 1; i += 2) for (int j = -1; j <= 1; j += 2) {
        float wx0 = i > 0 ? 0.70f : -1.00f, wz0 = j > 0 ? 1.12f : -1.72f;
        box(wx0, 0, wz0, wx0 + 0.30f, 0.50f, wz0 + 0.60f, 24, 24, 26);
    }
    glPopMatrix(1);
}

// ---------------------------------------------------------------- MS-15: night look, traffic and glow
static int world_fog_on;
static void world_fog(int on)
{
    world_fog_on = on;
    glDisable(GL_FOG);       /* the look is carried by the horizon glow, the skyline and the lamp pools:
                              * hardware fog needs POLY_FOG on every recorded poly, so it stays off */
}

/* camera-space horizon glow: a skybox band drawn behind the streets at the start of every world frame */
static void world_horizon(void)
{
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glBindTexture(0, 0);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(58));
    /* sodium dusk over North Memphis: hot coral on the roofline, through magenta and violet into deep indigo */
    static const float Y[9] = { -9.0f, 4.0f, 4.6f, 5.3f, 6.2f, 7.4f, 9.2f, 12.5f, 30.0f };
    static const int RB[8] = { 70, 255, 226, 168, 108, 62, 34, 22 };
    static const int GB[8] = { 26, 110, 72, 48, 32, 22, 16, 12 };
    static const int BB[8] = { 54, 96, 110, 112, 104, 84, 62, 48 };
    BEGIN(GL_QUADS);
    for (int b = 0; b < 8; b++) {
        glColor3b(RB[b], GB[b], BB[b]);
        V(-23.0f, Y[b], -30.0f); V(23.0f, Y[b], -30.0f); V(23.0f, Y[b + 1], -30.0f); V(-23.0f, Y[b + 1], -30.0f);
    }
    END();
    glPopMatrix(1);
}

/* a ring of dark North Memphis roofs and water towers around the camera, with a few lit windows.
 * drawn in camera space (identity view matrix) 28 m out, so it always sits between the horizon bands and
 * the town's own buildings; seeds come from the world angle, so the skyline is steady while the camera turns. */
static void world_skyline(float camx, float camz, float yawdeg)
{
    (void)camx; (void)camz;
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glBindTexture(0, 0);
    for (int k = 0; k < 24; k++) {
        float theta = k * 15.0f - yawdeg;
        while (theta > 180.0f) theta -= 360.0f;
        while (theta < -180.0f) theta += 360.0f;
        if (theta > 86.0f || theta < -86.0f) continue;
        if ((k % 6) == 2) continue;                         /* a gap in the row lets the full sunset through */
        float sr = sinf(theta / 57.3f), cr = cosf(theta / 57.3f);
        float dist = 28.0f + (k % 3) * 0.9f;
        float cx = sr * dist, cz = -cr * dist;             /* camera-space position (forward is -z) */
        float tx = cr, tz = sr;                            /* tangent along the row */
        float hw = 2.2f + ((k * 5) % 3) * 0.9f;
        float h = 4.5f + ((k * 7) % 5) * 1.4f + ((k & 1) ? 0.0f : 2.2f);
        int sh = k & 3;
        if (k == 13) {                                      /* the Memphis Pyramid: the landmark of the sigil lore, with a lit cap */
            glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(59));
            BEGIN(GL_TRIANGLES);
            glColor3b(16 + sh * 2, 12 + sh, 32);
            V(cx - tx * 6.6f, -5.2f, cz - tz * 6.6f); V(cx + tx * 6.6f, -5.2f, cz + tz * 6.6f); V(cx, 12.8f, cz);
            END();
            glPolyFmt(POLY_ALPHA(30) | POLY_CULL_NONE | POLY_ID(59));
            BEGIN(GL_TRIANGLES);
            glColor3b(255, 198, 104);
            V(cx - tx * 1.15f, 9.2f, cz - tz * 1.15f); V(cx + tx * 1.15f, 9.2f, cz + tz * 1.15f); V(cx, 12.8f, cz);
            END();
            glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(59));
            BEGIN(GL_QUADS);
            glColor3b(255, 214, 128);
            V(cx - tx * 2.0f, -1.6f, cz - tz * 2.0f); V(cx + tx * 2.0f, -1.6f, cz + tz * 2.0f);
            V(cx + tx * 1.4f, -0.5f, cz + tz * 1.4f); V(cx - tx * 1.4f, -0.5f, cz - tz * 1.4f);
            glColor3b(180, 200, 255);
            V(cx - tx * 0.45f, 4.6f, cz - tz * 0.45f); V(cx + tx * 0.45f, 4.6f, cz + tz * 0.45f);
            V(cx + tx * 0.30f, 5.6f, cz + tz * 0.30f); V(cx - tx * 0.30f, 5.6f, cz - tz * 0.30f);
            END();
            continue;
        }
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(59));
        BEGIN(GL_QUADS);
        glColor3b(10 + sh * 3, 8 + sh * 2, 24 + sh * 5);
        V(cx - tx * hw, -5.2f, cz - tz * hw); V(cx + tx * hw, -5.2f, cz + tz * hw);
        V(cx + tx * hw, h - 4.8f, cz + tz * hw); V(cx - tx * hw, h - 4.8f, cz - tz * hw);
        if ((k % 5) == 1) {                                 /* a water tower breaks the roofline */
            glColor3b(6, 5, 16);
            V(cx - tx * 0.25f, h - 4.8f, cz - tz * 0.25f); V(cx + tx * 0.25f, h - 4.8f, cz + tz * 0.25f);
            V(cx + tx * 0.25f, h - 4.8f + 3.0f, cz + tz * 0.25f); V(cx - tx * 0.25f, h - 4.8f + 3.0f, cz - tz * 0.25f);
            glColor3b(16, 10, 28);
            V(cx - tx * 1.0f, h - 4.8f + 2.4f, cz - tz * 1.0f); V(cx + tx * 1.0f, h - 4.8f + 2.4f, cz + tz * 1.0f);
            V(cx + tx * 1.0f, h - 4.8f + 3.4f, cz + tz * 1.0f); V(cx - tx * 1.0f, h - 4.8f + 3.4f, cz - tz * 1.0f);
        }
        int rows = (int)((h - 0.9f) / 1.35f);
        for (int r = 0; r < rows; r++) {                    /* sparse lit windows: amber, a few cold blue */
            float wy = 1.3f + r * 1.35f - 4.8f;
            for (float wx = -hw + 0.8f; wx < hw - 0.8f; wx += 1.25f) {
                unsigned hsh = (unsigned)(k * 131 + r * 17 + (int)((wx + 12.0f) * 7.0f) * 7);
                if ((hsh % 5) != 0) continue;
                int blue = (hsh % 5) == 0;
                float bx = cx + tx * wx, bz = cz + tz * wx;
                glColor3b(blue ? 130 : 255, blue ? 190 : 204, blue ? 240 : 96);
                V(bx - tx * 0.30f, wy, bz - tz * 0.30f); V(bx + tx * 0.30f, wy, bz + tz * 0.30f);
                V(bx + tx * 0.30f, wy + 0.54f, bz + tz * 0.30f); V(bx - tx * 0.30f, wy + 0.54f, bz - tz * 0.30f);
            }
        }
        END();
    }
    glPopMatrix(1);
}

/* an untextured box in raw colour: lights ignore night_dim so they pop out of the dark */
static void raw_box(float x0, float y0, float z0, float x1, float y1, float z1, int r, int g, int b)
{
    BEGIN(GL_QUADS);
    glColor3b(r, g, b);
    V(x0, y1, z0); V(x1, y1, z0); V(x1, y1, z1); V(x0, y1, z1);
    V(x0, y0, z1); V(x1, y0, z1); V(x1, y1, z1); V(x0, y1, z1);
    V(x0, y0, z0); V(x1, y0, z0); V(x1, y1, z0); V(x0, y1, z0);
    V(x0, y0, z0); V(x0, y0, z1); V(x0, y1, z1); V(x0, y1, z0);
    V(x1, y0, z0); V(x1, y0, z1); V(x1, y1, z1); V(x1, y1, z0);
    END();
}

/* a flat pool of light on the ground */
static void glow_disc(float x, float z, float r, int cr, int cg, int cb, int alpha, int id)
{
    glBindTexture(0, 0);
    glPolyFmt(POLY_ALPHA(alpha) | POLY_CULL_NONE | POLY_ID(id));
    static const float RC[12] = { 1.0f, 0.866f, 0.5f, 0.0f, -0.5f, -0.866f, -1.0f, -0.866f, -0.5f, 0.0f, 0.5f, 0.866f };
    static const float RS[12] = { 0.0f, 0.5f, 0.866f, 1.0f, 0.866f, 0.5f, 0.0f, -0.5f, -0.866f, -1.0f, -0.866f, -0.5f };
    BEGIN(GL_TRIANGLES);
    glColor3b(cr, cg, cb);
    for (int i = 0; i < 12; i++) {
        int j = (i + 1) & 11;
        V(x, 0.045f, z); V(x + RC[i] * r, 0.045f, z + RS[i] * r); V(x + RC[j] * r, 0.045f, z + RS[j] * r);
    }
    END();
}

/* one sodium streetlamp: two warm pools on the pavement and a bright head that reads from down the block */
static void lamp_glow(int idx, float x, float z, float head_y)
{
    glow_disc(x, z, 2.8f, 255, 178, 88, 6, 40);
    glow_disc(x, z, 1.4f, 255, 204, 118, 9, 41);
    glBindTexture(0, 0);
    glPolyFmt(POLY_ALPHA(14) | POLY_CULL_NONE | POLY_ID(42));
    BEGIN(GL_QUADS);
    glColor3b(232, 206, 150);
    V(x - 0.26f, head_y - 0.26f, z); V(x + 0.26f, head_y - 0.26f, z); V(x + 0.26f, head_y + 0.26f, z); V(x - 0.26f, head_y + 0.26f, z);
    V(x, head_y - 0.26f, z - 0.26f); V(x, head_y - 0.26f, z + 0.26f); V(x, head_y + 0.26f, z + 0.26f); V(x, head_y + 0.26f, z - 0.26f);
    END();
    glPolyFmt(POLY_ALPHA(5) | POLY_CULL_NONE | POLY_ID(42));
    BEGIN(GL_QUADS);
    glColor3b(255, 196, 104);
    V(x - 0.55f, head_y - 0.55f, z); V(x + 0.55f, head_y - 0.55f, z); V(x + 0.55f, head_y + 0.55f, z); V(x - 0.55f, head_y + 0.55f, z);
    V(x, head_y - 0.55f, z - 0.55f); V(x, head_y - 0.55f, z + 0.55f); V(x, head_y + 0.55f, z + 0.55f); V(x, head_y + 0.55f, z - 0.55f);
    END();
}

/* two cars on the block: one rolls down the road, one waits parked on the kerb: the street moves at night */

/* warm headlight beam on the road in front of a car */
static void car_beams(float x, float z, float a)
{
    float sa = sinf(a / 57.3f), ca = cosf(a / 57.3f);
    glBindTexture(0, 0);
    glPolyFmt(POLY_ALPHA(6) | POLY_CULL_NONE | POLY_ID(47));
    BEGIN(GL_QUADS);
    glColor3b(255, 214, 140);
    V(x + sa * 2.1f - ca * 0.80f, 0.04f, z + ca * 2.1f + sa * 0.80f);
    V(x + sa * 2.1f + ca * 0.80f, 0.04f, z + ca * 2.1f - sa * 0.80f);
    V(x + sa * 6.4f + ca * 2.10f, 0.04f, z + ca * 6.4f - sa * 2.10f);
    V(x + sa * 6.4f - ca * 2.10f, 0.04f, z + ca * 6.4f + sa * 2.10f);
    END();
}

/* every light in the district that is not baked into the ground: pools under the lamps, shop and studio
 * spill, the ritual candles at the chapter spots, and car headlights */
static void world_glow(float px, float pz, float camx, float camz, float scy, float ccy)
{
    (void)px; (void)pz; (void)scy; (void)ccy;
    for (int li = 0; li < 2; li++) {
        if (cur == 4 && li > 0) break;                     /* Four Corners has one lamp */
        float lx = LAMP_POS[cur][li][0], lz = LAMP_POS[cur][li][1], lh = LAMP_POS[cur][li][2];
        if ((lx - camx) * (lx - camx) + (lz - camz) * (lz - camz) < 900.0f) lamp_glow(li, lx, lz, lh - 0.18f);
    }
    /* open doors spill their light on the sidewalk: gold for the shops and the TAPE LAB, blood red under the Crypt */
    for (int i = 0; i < dd->nb; i++) {
        const Bldg *b = &dd->b[i];
        if (b->kind != K_SHOP && b->kind != K_STUDIO && b->kind != K_ROOM && b->kind != K_GAMBLE && b->kind != K_FINAL) continue;
        float dx, dz; door_pos(b, &dx, &dz);
        if ((dx - camx) * (dx - camx) + (dz - camz) * (dz - camz) > 625.0f) continue;
        int studio = b->kind == K_STUDIO;
        int pulse = (studio || b->kind == K_ROOM || b->kind == K_FINAL) ? ((frame >> 5) & 1) : 0;
        int gr = 250, gg = 186, gb = 96;                    /* shops: gold */
        if (studio) { gr = 255; gg = 70; gb = 44; }         /* Crypt: blood red */
        else if (b->kind == K_ROOM) { gr = 255; gg = 84; gb = 168; }    /* clubs: hot pink */
        else if (b->kind == K_GAMBLE) { gr = 96; gg = 236; gb = 120; }  /* back rooms: dirty green */
        else if (b->kind == K_FINAL) { gr = 255; gg = 128; gb = 56; }   /* final warehouse: fire orange */
        glow_disc(dx, dz, 2.6f, gr, gg, gb, 8 + pulse, 43);
        glow_disc(dx, dz, 1.4f, 255, studio ? 160 : (gg < 120 ? 200 : gg), studio ? 90 : (gb < 120 ? 110 : gb), 12, 44);
    }
    /* candles and chalk at the chapter spot: the ritual places from the film exist in the world */
    for (int d = 0; d < NDIST; d++) {
        float sx, sz;
        if (!street_spot_pos(d, &sx, &sz)) continue;
        if ((sx - camx) * (sx - camx) + (sz - camz) * (sz - camz) > 625.0f) continue;
        int fl = (int)(frame * 0.21f + d * 2.0f) & 3;
        glow_disc(sx, sz, 2.0f, 255, 116, 46, 10 + (fl & 1), 45);
        glBindTexture(0, 0);
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(46));
        for (int c = 0; c < 5; c++) {
            float a = c * 1.2566f + 0.4f, cx2 = sx + cosf(a) * 1.05f, cz2 = sz + sinf(a) * 1.05f;
            float fh = 0.34f - ((fl + c) & 1) * 0.07f;
            raw_box(cx2 - 0.04f, 0.01f, cz2 - 0.04f, cx2 + 0.04f, 0.03f, cz2 + 0.04f, 214, 206, 180);   /* chalk */
            raw_box(cx2 - 0.05f, 0.03f, cz2 - 0.05f, cx2 + 0.05f, 0.16f, cz2 + 0.05f, 232, 220, 170);   /* candle */
            raw_box(cx2 - 0.03f, 0.16f, cz2 - 0.03f, cx2 + 0.03f, 0.16f + fh * 0.4f, cz2 + 0.03f, 255, 196, 70);
            raw_box(cx2 - 0.015f, 0.16f, cz2 - 0.015f, cx2 + 0.015f, 0.16f + fh, cz2 + 0.015f, 255, 240, 170);
        }
    }
    if (cur == 6) glow_disc(0.0f, -24.0f, 4.0f, 255, 200, 96, 8 + ((frame >> 5) & 1), 45);   /* the Pyramid cap */
    /* headlight beams: the Regal and the traffic */
    if (in_car || ((car.x - camx) * (car.x - camx) + (car.z - camz) * (car.z - camz) < 900.0f)) car_beams(car.x, car.z, car.a);
    for (int i = 0; i < 2; i++) {
        if (!tcar[i].on) continue;
        if ((tcar[i].x - camx) * (tcar[i].x - camx) + (tcar[i].z - camz) * (tcar[i].z - camz) > 900.0f) continue;
        car_beams(tcar[i].x, tcar[i].z, tcar[i].a);
    }
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0));
}

static void traffic_init(void)
{
    int d = cur; if (d < 0 || d >= NDIST) d = 0;
    /* slot 0: one car rolling down the street in its lane; slot 1: one car parked on the block for the taking */
    tcar[0].on = 1; tcar[0].parked = 0; tcar[0].col = (u8)(1 + ((d + 1) & 3));
    tcar_kind[0] = (u8)(d % 3);
    if (d == 3 || d == 5) { tcar[0].x = -30.0f; tcar[0].z = -2.0f; tcar[0].a = 90.0f; tcar[0].speed = 0.15f; }        /* Hyde / Riverside: east-west road */
    else if (d == 1 || d == 2) { tcar[0].x = -32.0f; tcar[0].z = 6.0f; tcar[0].a = 90.0f; tcar[0].speed = 0.15f; }  /* Frayser / Raleigh: market street */
    else if (d == 6) { tcar[0].x = -2.15f; tcar[0].z = 26.0f; tcar[0].a = 180.0f; tcar[0].speed = 0.16f; }         /* Pyramid: road south */
    else { tcar[0].x = -2.15f; tcar[0].z = -26.0f + (rand() & 15); tcar[0].a = 0; tcar[0].speed = 0.16f; }  /* Smokey / Whitehaven: main road south */
    static const float PKX[7] = { 2.7f, 2.7f, 0.0f, 2.7f, 2.7f, 2.7f, 10.0f };
    static const float PKZ[7] = { 15.5f, 1.0f, -22.0f, -18.0f, 15.5f, 15.5f, 6.0f };
    tcar[1].on = 1; tcar[1].parked = 1; tcar[1].speed = 0.0f;
    tcar[1].x = PKX[d]; tcar[1].z = PKZ[d]; tcar[1].a = 0.0f; tcar[1].col = (u8)(1 + (d & 3));
    { static const u8 PK_KIND[7] = { 0, 1, 2, 1, 0, 2, 1 }; tcar_kind[1] = PK_KIND[d < 0 || d >= 7 ? 0 : d]; }
}
static int traffic_clear(int i, float x, float z, float a, float ppx, float ppz)
{
    if (blocked(x, z)) return 0;
    if (cur == 0 || cur == 4) { if (x < -3.2f || x > 3.2f || z < -32.5f || z > 32.5f) return 0; }
    else if (cur == 3 || cur == 5) { if (z < -3.4f || z > 3.4f || x < -33.0f || x > 33.0f) return 0; }
    else if (cur == 6) { if (x < -3.2f || x > 3.2f || z < -12.5f || z > 32.5f) return 0; }
    else { if (z < 5.4f || z > 8.6f || x < -33.0f || x > 33.0f) return 0; }
    for (int j = 0; j < 2; j++) {
        if (j == i || !tcar[j].on) continue;
        if (obb_hit(x, z, a, tcar[j].x, tcar[j].z, tcar[j].a, CAR_CLASS[tcar_kind[i]].hl, CAR_CLASS[tcar_kind[i]].hw, CAR_CLASS[tcar_kind[j]].hl, CAR_CLASS[tcar_kind[j]].hw)) return 0;
    }
    if (obb_hit(x, z, a, car.x, car.z, car.a, CAR_CLASS[tcar_kind[i]].hl, CAR_CLASS[tcar_kind[i]].hw, CAR_CLASS[car_kind].hl, CAR_CLASS[car_kind].hw)) return 0;
    if (!in_car && car_at(x, z, a, ppx, ppz)) return 0;                 /* stop for a person in the road */
    return 1;
}
static void traffic_step(float ppx, float ppz)
{
    for (int i = 0; i < 2; i++) {
        TCar *t = &tcar[i];
        if (!t->on || t->parked) continue;
        float nx = t->x + sinf(t->a / 57.3f) * t->speed, nz = t->z + cosf(t->a / 57.3f) * t->speed;
        if (traffic_clear(i, nx, nz, t->a, ppx, ppz)) { t->x = nx; t->z = nz; }   /* wait, do not wrap through the map */
    }
}
static void traffic_draw(float camx, float camz, float scy, float ccy)
{
    for (int i = 0; i < 2; i++) {
        TCar *t = &tcar[i];
        if (!t->on) continue;
        float dx = t->x - camx, dz = t->z - camz;
        if (dx * dx + dz * dz > 900.0f || !in_view(dx, dz, scy, ccy, 3.0f)) continue;
        int k = t->col; if (k < 0 || k > 4) k = 0;
        int r = CAR_PAL[k][0], g = CAR_PAL[k][1], b = CAR_PAL[k][2];
        glPushMatrix();
        glTranslatef(t->x * SC, 0, t->z * SC);
        glRotateY(t->a);
        if (tcar_kind[i] == 1) glScalef(0.95f, 0.84f, 0.88f);
        else if (tcar_kind[i] == 2) glScalef(1.05f, 1.28f, 1.08f);
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(20 + i));
        glBindTexture(0, 0);
        box(-0.88f, 0.26f, -1.95f, 0.88f, 0.80f, 1.95f, r, g, b);
        box(-0.80f, 0.80f, -1.05f, 0.80f, 1.46f, 0.62f, r, g, b);
        box(-0.70f, 0.88f, 0.58f, 0.70f, 1.40f, 0.68f, 28, 44, 58);
        box(-0.78f, 0.88f, -1.10f, 0.78f, 1.40f, -1.02f, 28, 44, 58);
        for (int j = -1; j <= 1; j += 2) {
            float wx0 = j > 0 ? 0.66f : -0.96f;
            for (int q = -1; q <= 1; q += 2) { float wz0 = q > 0 ? 1.08f : -1.62f; box(wx0, 0, wz0, wx0 + 0.30f, 0.46f, wz0 + 0.54f, 20, 20, 24); }
        }
        raw_box(-0.86f, 0.62f, 1.96f, -0.56f, 0.80f, 2.02f, 250, 240, 190);
        raw_box(0.56f, 0.62f, 1.96f, 0.86f, 0.80f, 2.02f, 250, 240, 190);
        raw_box(-0.86f, 0.60f, -2.02f, -0.34f, 0.84f, -1.96f, 220, 26, 26);
        raw_box(0.34f, 0.60f, -2.02f, 0.86f, 0.84f, -1.96f, 220, 26, 26);
        glPopMatrix(1);
    }
}

/* the night sound bed: one low one-shot every few seconds, picked by the weather and the dice */
static void ambient_sound(void)
{
    if (rain_now()) { sfx(SFX_RAIN); return; }
    int r = rand() & 7;
    if (world_ending == 1) {                                 /* the tapes burned: a quiet, safer street */
        if (r <= 3) sfx(SFX_DOG); else if (r <= 5) sfx(SFX_TRAIN); else sfx(SFX_BELL);
        return;
    }
    if (world_ending == 2) {                                 /* the hustle kept: sirens, shots and dogs */
        if (r <= 2) sfx(SFX_SHOTFAR); else if (r <= 4) sfx(SFX_SIREN); else if (r == 5) sfx(SFX_GUN); else sfx(SFX_DOG);
        return;
    }
    if (r <= 2) sfx(SFX_DOG);
    else if (r <= 4) sfx(SFX_TRAIN);
    else if (r == 5) sfx(SFX_SHOTFAR);
    else if (r == 6) sfx(SFX_SIREN);
    else sfx(SFX_BELL);
}

/* Driving to any end of this place's road loads whatever that direction leads to, and puts the car at the
 * opposite end of the new road, facing in. Each direction has its own place (ROAD.to), so north and south of
 * the same road are two different towns. */
/* the position of exit i in district d (for the story waypoint when it points at a road out) */
int world_exit_pos(int d, int i, float *x, float *z)
{
    if (d < 0 || d >= NDIST || i < 0 || i >= DIST[d].ne) return 0;
    *x = DIST[d].e[i].x; *z = DIST[d].e[i].z;
    return 1;
}

static void road_travel(void)
{
    const Road *r = &ROAD[cur]; float lim = 34.0f; int d = -1;   /* before the map edge stops the car, so the change always fires */
    if (fabsf(car.x - r->lane) < 5.0f && car.z < -lim) d = 0;
    else if (fabsf(car.x - r->lane) < 5.0f && car.z > lim) d = 1;
    else if (fabsf(car.z - r->lane) < 5.0f && car.x > lim) d = 2;
    else if (fabsf(car.z - r->lane) < 5.0f && car.x < -lim) d = 3;
    if (d < 0 || r->to[d] == 255) return;             /* no road that way: the map edge stops the car */
    cur = r->to[d]; dd = &DIST[cur];
    build_district(); phone_static(); street_enter_district(cur);
    { const Road *n = &ROAD[cur]; float t = 33.0f;
      int e = d == 0 ? 1 : d == 1 ? 0 : d == 2 ? 3 : 2;        /* the end you come in at */
      if (e < 2) { car.x = n->lane; car.z = e == 0 ? -t : t; car.a = e == 0 ? 0 : 180; }       /* arrive at the opposite end, facing in */
      else { car.z = n->lane; car.x = e == 2 ? t : -t; car.a = e == 2 ? 270 : 90; }
    }
    car.speed = 0.10f; car_col = 0; car_kind = 0; body_roll = 0;   /* a fresh Regal waits at the other end of the road */
    in_car = 1; near_car = 0; near_tcar = -1; road_moved = 1;
    talk_npc = -1; prompt_door = -1; prompt_exit = -1;
    dcard_t = 160; dcard_d = cur; station = 0; station_apply();
    street_place(car.x, car.z); game_save();          /* the arrival is the new checkpoint */
}

static void walk_pose_simple(Pose *p, float walk, float speed, int run)
{
    memset(p, 0, sizeof *p);
    float s = sinf(walk), amp = speed > 0.001f ? 1.0f : 0.0f;
    p->sh[0] = 8 - 22 * s * amp * (run ? 1.6f : 1); p->sh[1] = 8 + 22 * s * amp * (run ? 1.6f : 1);
    p->roll[0] = p->roll[1] = 10; p->el[0] = p->el[1] = run && amp ? 80 : 14;
    p->hip[0] = 24 * s * amp * (run ? 1.4f : 1); p->hip[1] = -24 * s * amp * (run ? 1.4f : 1);
    p->kn[0] = (s < 0 ? -s * 34 : 4) * amp + 3; p->kn[1] = (s > 0 ? s * 34 : 4) * amp + 3;
    p->hroll[0] = p->hroll[1] = 4;
    p->torso = run && amp ? 12 : sinf(frame * 0.06f) * 1.2f;
    p->py = -MAT_Y - fabsf(s) * 0.03f * amp + sinf(frame * 0.06f) * 0.006f;
}

/* The day in the street: in the morning everybody walks to work, in the evening everybody walks home, and in
 * between they drift around their own patch. The clock is the only thing that moves them, so the same street
 * is a different street at nine in the morning and at ten at night. */
static void npc_update(Npc *n, int i, float px, float pz)
{
    if (n->down) { n->down--; n->speed = 0; return; }    /* on the ground after the car hit them */
    if (n->fear > 0) {                                    /* MS-28: gunfire panic, run from the shot */
        float dx = n->hx - n->x, dz = n->hz - n->z, dd = sqrtf(dx * dx + dz * dz);
        n->speed = 0;
        if (dd > 0.35f) {
            float sp = 0.062f, nx = n->x + dx / dd * sp, nz = n->z + dz / dd * sp;
            if (!blocked(nx, nz)) { n->x = nx; n->z = nz; n->speed = sp; n->walk += sp * 9.0f; n->yaw = atan2f(dx, dz) * 57.3f; }
            else { n->hx = n->x; n->hz = n->z; }
        }
        if (--n->fear == 0) n->timer = 0;
        return;
    }
    {   /* a shot within 14 m: drop the schedule and run the other way (GTA pedestrian panic) */
        float gx, gz;
        if (street_gunshot(&gx, &gz)) {
            float dx = n->x - gx, dz = n->z - gz, q = dx * dx + dz * dz;
            if (q < 196.0f) {
                float l = sqrtf(q) + 0.001f;
                n->fear = 150;
                n->hx = n->x + dx / l * 8.0f; n->hz = n->z + dz / l * 8.0f;
                if (n->hx < -34.0f) n->hx = -34.0f; else if (n->hx > 34.0f) n->hx = 34.0f;
                if (n->hz < -34.0f) n->hz = -34.0f; else if (n->hz > 34.0f) n->hz = 34.0f;
                return;
            }
        }
    }
    if (i == talk_npc) { n->speed = 0; n->yaw = atan2f(px - n->x, pz - n->z) * 57.3f; return; }
    const NpcDef *d = n->d;
    if (d->act) { n->speed = 0; return; }                /* dancers, dice players and leaners hold their spot */
    int h = clock_min / 60, bi = -1;
    if (d->sched) {
        if (d->work >= 0 && h >= d->w0 && h < d->w1) bi = d->work;      /* the shift comes first: night work exists */
        else if (h >= 21 || h < 7) bi = d->home;
    }
    if (bi >= 0 && bi < dd->nb) {                     /* walk to the door of the place that owns this hour */
        float tx, tz; door_pos(&dd->b[bi], &tx, &tz);
        n->hx = tx + (i % 3 - 1) * 1.1f; n->hz = tz + (i % 2 ? 0.7f : -0.7f);
        n->timer = 240;
    } else if (--n->timer <= 0) {
        n->timer = 120 + rand() % 240;
        if (rand() & 1) { float a = (rand() % 628) / 100.0f; n->hx = d->x + cosf(a) * 3; n->hz = d->z + sinf(a) * 3; }
    }
    float dx = n->hx - n->x, dz = n->hz - n->z, dd2 = sqrtf(dx * dx + dz * dz);
    n->speed = 0;
    if (dd2 > 0.3f) {
        float sp = dd2 > 4.0f ? 0.034f : 0.018f;      /* a long walk to work is a proper walk */
        if (n->hurt) sp *= 0.55f;                     /* hurt by a car: they limp for the rest of the day */
        float nx = n->x + dx / dd2 * sp, nz = n->z + dz / dd2 * sp;
        if (!blocked(nx, nz)) { n->x = nx; n->z = nz; n->speed = sp; n->walk += sp * 7.5f; n->yaw = atan2f(dx, dz) * 57.3f; }
        else { n->hx = n->x; n->hz = n->z; }
    }
}

/* The in-game save screen: three slots. A saves into (or loads from) the selected slot, X erases (press
 * again to confirm), B goes back. SAVE GAME asks for a second A before it overwrites a slot that is not the
 * one in play. Returns 1 when the world must be left so the boot loop reloads the active slot (a slot was
 * loaded, or the slot in play was erased). */
static int slot_screen(int save_mode)
{
    int sel = caw_active_slot(), dirty = 1, arm_ow = -1, arm_del = -1; char note[40] = "";
    if (sel < 0 || sel >= ICW_SAVE_SLOTS) sel = 0;
    while (1) {
        if (dirty) {
            dirty = 0;
            u16 *fb = ui_back;
            for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3 + y / 48, 2 + y / 64, 8 + y / 32));
            fill_rect(fb, 0, 0, 256, 30, RGB15(8, 3, 14)); fill_rect(fb, 0, 30, 256, 32, RGB15(29, 23, 7));
            draw_text_c(fb, font_big_bin, 128, 5, save_mode ? "SAVE GAME" : "LOAD GAME", RGB15(31, 31, 31));
            draw_text_c(fb, font_ui_bin, 128, 19, "NORTH MEMPHIS - PICK A SLOT", RGB15(31, 27, 10));
            for (int i = 0; i < ICW_SAVE_SLOTS; i++) {
                int y0 = 40 + i * 38, h = 32;
                char nm[24], b[56]; int day = 0, money = 0, ch = 0, done = 0, tp = 0;
                int valid = caw_slot_info(i, nm, sizeof nm, &day, &money, &ch, &done, &tp);
                fill_rect(fb, 12, y0, 244, y0 + h, i == sel ? RGB15(24, 18, 4) : RGB15(5, 5, 10));
                if (i == sel) {
                    fill_rect(fb, 12, y0, 244, y0 + 1, RGB15(31, 27, 10)); fill_rect(fb, 12, y0 + h - 1, 244, y0 + h, RGB15(31, 27, 10));
                    fill_rect(fb, 12, y0, 13, y0 + h, RGB15(31, 27, 10)); fill_rect(fb, 243, y0, 244, y0 + h, RGB15(31, 27, 10));
                }
                if (!valid) {
                    sprintf(b, "SLOT %d   NEW GAME", i + 1); draw_text_c(fb, font_ui_bin, 128, y0 + 4, b, RGB15(31, 31, 31));
                    draw_text_c(fb, font_ui_bin, 128, y0 + 17, save_mode ? "EMPTY - A: SAVE HERE" : "EMPTY SLOT", RGB15(16, 18, 24));
                } else {
                    sprintf(b, "SLOT %d   %s%s", i + 1, nm, i == caw_active_slot() ? "  (NOW)" : "");
                    draw_text_fit(fb, font_ui_bin, 128, y0 + 4, b, RGB15(31, 27, 10), 220);
                    sprintf(b, "DAY %d  $%d  MASTERS %d/8  DISTRICT %d", day, money, tp, ch + 1);
                    (void)done;
                    draw_text_fit(fb, font_ui_bin, 128, y0 + 17, b, RGB15(20, 28, 20), 220);
                }
            }
            if (note[0]) draw_text_c(fb, font_ui_bin, 128, 158, note, RGB15(31, 27, 10));
            else if (!save_has_media()) draw_text_c(fb, font_ui_bin, 128, 158, "NO CHIP OR SD - SAVES LAST THIS RUN", RGB15(26, 16, 10));
            else draw_text_c(fb, font_ui_bin, 128, 158, "3 SAVE SLOTS", RGB15(18, 20, 26));
            draw_text_c(fb, font_ui_bin, 128, 174, save_mode ? "A: SAVE   X: ERASE   B: BACK" : "A: LOAD   X: ERASE   B: BACK", RGB15(20, 21, 27));
            ui_flip(sub);
        }
        input_scan();
        u32 k = keys_down();
        if (k & KEY_B) return 0;
        if (k & KEY_UP) { sel = (sel + ICW_SAVE_SLOTS - 1) % ICW_SAVE_SLOTS; arm_ow = arm_del = -1; note[0] = 0; dirty = 1; }
        if (k & KEY_DOWN) { sel = (sel + 1) % ICW_SAVE_SLOTS; arm_ow = arm_del = -1; note[0] = 0; dirty = 1; }
        if (k & KEY_X) {
            if (caw_slot_info(sel, 0, 0, 0, 0, 0, 0, 0)) {
                if (arm_del == sel) {
                    int active = (sel == caw_active_slot());
                    caw_erase_slot(sel);
                    if (active) return 1;               /* the slot in play is gone: leave the world and start fresh */
                    arm_del = -1; strcpy(note, "SLOT ERASED"); sfx(SFX_COIN);
                } else { arm_del = sel; arm_ow = -1; strcpy(note, "PRESS X AGAIN TO ERASE"); sfx(SFX_UI); }
            } else { strcpy(note, "SLOT IS ALREADY EMPTY"); sfx(SFX_UI); }
            dirty = 1;
        }
        int pick = -1;
        if (k & (KEY_A | KEY_START)) pick = sel;
        if (k & KEY_TOUCH) {
            touchPosition tp; touch_get(&tp);
            for (int i = 0; i < ICW_SAVE_SLOTS; i++) {
                int y0 = 40 + i * 38;
                if (tp.px >= 12 && tp.px < 244 && tp.py >= y0 && tp.py < y0 + 32) {
                    if (sel == i) pick = i;
                    else { sel = i; arm_ow = arm_del = -1; note[0] = 0; }
                    dirty = 1;
                }
            }
        }
        if (pick >= 0) {
            int valid = caw_slot_info(pick, 0, 0, 0, 0, 0, 0, 0);
            if (save_mode) {
                if (valid && pick != caw_active_slot() && arm_ow != pick) { arm_ow = pick; arm_del = -1; strcpy(note, "PRESS A AGAIN TO OVERWRITE"); sfx(SFX_UI); }
                else {
                    int ok = caw_save_slot(pick);
                    arm_ow = arm_del = -1;
                    strcpy(note, !ok ? "SAVE FAILED" : (save_has_media() ? "SAVED" : "SAVED - THIS RUN ONLY"));
                    sfx(ok ? SFX_OK : SFX_BELL);
                }
                dirty = 1;
            } else {
                if (!valid) { strcpy(note, "SLOT IS EMPTY"); sfx(SFX_BELL); dirty = 1; }
                else { caw_load_slot(pick); sfx(SFX_OK); return 1; }
            }
        }
        swiWaitForVBlank();
    }
}

// START menu: resume, save game, load game, the street radio (your Crypt Studio track), quit to title.
// Returns 1 to leave the world (the boot loop reloads the active slot).
#define PAUSE_N 5
static int pause_menu(int player)
{
    (void)player;
    int sel = 0, dirty = 1; char note[44] = "";
    while (1) {
        static const char *const G[4] = { "RESUME", "SAVE GAME", "LOAD GAME", "QUIT TO TITLE" };
        if (dirty) {
            dirty = 0;
            u16 *fb = ui_back;
            for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3 + y / 44, 2 + y / 64, 5 + y / 28));
            fill_rect(fb, 0, 0, 256, 24, RGB15(8, 2, 10)); fill_rect(fb, 0, 24, 256, 26, RGB15(26, 16, 5));
            draw_text_c(fb, font_big_bin, 128, 4, "PAUSED", RGB15(31, 31, 31));
            draw_text_c(fb, font_ui_bin, 128, 29, "NORTH MEMPHIS", RGB15(24, 14, 8));
            for (int i = 0; i < PAUSE_N; i++) {
                int y0 = 42 + i * 24, h = 21;
                char lab[32];
                if (i == 3) snprintf(lab, sizeof lab, "RADIO: MY TRACK %s", phonk_radio_on() ? "ON" : "OFF");
                else snprintf(lab, sizeof lab, "%s", G[i < 3 ? i : 3]);
                fill_rect(fb, 12, y0, 244, y0 + h, i == sel ? RGB15(22, 12, 4) : RGB15(5, 5, 9));
                if (i == sel) { fill_rect(fb, 12, y0, 244, y0 + 1, RGB15(31, 22, 8)); fill_rect(fb, 12, y0 + h - 1, 244, y0 + h, RGB15(31, 22, 8)); }
                draw_text_c(fb, font_big_bin, 128, y0 + (h - 13) / 2, lab, RGB15(31, 31, 31));
            }
            { char sb[64]; sprintf(sb, "SLOT %d %s   3 SLOTS", caw_active_slot() + 1, caw_slot_info(caw_active_slot(), 0, 0, 0, 0, 0, 0, 0) ? "IN USE" : "EMPTY"); draw_text_c(fb, font_ui_bin, 128, 164, sb, RGB15(18, 20, 26)); }
            if (note[0]) draw_text_fit(fb, font_ui_bin, 128, 172, note, RGB15(24, 31, 20), 244);
            draw_text(fb, font_ui_bin, 6, 181, "TAP, OR UP/DOWN + A      B: BACK", RGB15(20, 21, 27));
            ui_flip(sub);
        }
        input_scan();
        u32 k = keys_down();
        int pick = -1;
        if (k & KEY_UP) { sel = (sel + PAUSE_N - 1) % PAUSE_N; dirty = 1; }
        if (k & KEY_DOWN) { sel = (sel + 1) % PAUSE_N; dirty = 1; }
        if (k & KEY_A) pick = sel;
        if (k & KEY_TOUCH) { touchPosition tp; touch_get(&tp); for (int i = 0; i < PAUSE_N; i++) { int y0 = 42 + i * 24, h = 21; if (tp.py >= y0 && tp.py < y0 + h) pick = i; } }
        if (k & (KEY_B | KEY_START)) return 0;
        if (pick == 0) return 0;
        if (pick == 1) { if (slot_screen(1)) return 1; dirty = 1; }
        if (pick == 2) { if (slot_screen(0)) return 1; dirty = 1; }
        if (pick == 3) {
            phonk_radio(!phonk_radio_on());
            if (phonk_radio_on()) snprintf(note, sizeof note, "RADIO: %s", studio_track_name());
            else strcpy(note, "RADIO: BLOCK MUSIC");
            sfx(SFX_UI); dirty = 1;
        }
        if (pick == 4) { game_save(); return 1; }
        swiWaitForVBlank();
    }
}


/* The street at night: the sky darkens with the clock, and the people without a schedule go home. */
static int npc_out(const NpcDef *d)
{
    if (life_locked() && d->fs && d->fs == (u8)movein) return 0;   /* locked in the house, unseen by the town */
    (void)d;
    return 1;   /* North Memphis stays outside after dark: the dice game, the dancers and the cruise go on at night */
}
static int rain_now(void)
{
#ifdef WORLD_WEATHER
    return WORLD_WEATHER;
#else
    return day_no > 0 && (day_no % 3) == 0;       /* every third day is a rain day */
#endif
}
static void draw_rain(float px, float pz)
{
    static float rx[40], rz[40];
    static int rain_init;
    if (!rain_init) {
        for (int i = 0; i < 40; i++) {
            float a = i * 2.399f, rad = 1.6f + (i % 6) * 0.85f;
            rx[i] = cosf(a) * rad; rz[i] = sinf(a) * rad;
        }
        rain_init = 1;
    }
    glBindTexture(0, 0);
    glPolyFmt(POLY_ALPHA(18) | POLY_CULL_NONE | POLY_ID(30));
    glPushMatrix();
    glTranslatef(px * SC, 0, pz * SC);
    BEGIN(GL_QUADS);
    for (int i = 0; i < 40; i++) {
        float wx = rx[i], wz = rz[i];
        int ph = (frame * 16 + i * 43) % 420;          // same 4.2 m fall as before, without fmodf/sinf/cosf per drop
        float y = (420 - ph) * 0.01f;
        C(176, 208, 240);
        V(wx, y, wz); V(wx + 0.05f, y + 0.55f, wz); V(wx + 0.03f, y + 0.55f, wz + 0.025f); V(wx - 0.02f, y, wz + 0.025f);
    }
    END();
    glPopMatrix(1);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0));
}
/* the opening film's sky override (world.c): red strobe on the ritual cut, near black on the tape label */
static int north_sky_on, north_sky_r, north_sky_g, north_sky_b;
static void sky_now(void)
{
    if (north_sky_on) { glClearColor(north_sky_r, north_sky_g, north_sky_b, 31); return; }
    int h = clock_min / 60, r = dd->sky[0], g = dd->sky[1], b = dd->sky[2];
    if (rain_now()) { r = r * 3 / 5; g = g * 3 / 5; b = b * 7 / 10; }
    if (h >= 22 || h < 5) { r = 2; g = 2; b = 8; }
    else if (h < 7) { r = r * 2 / 3; g = g * 2 / 3; b = b * 3 / 4; }
    else if (h >= 20) { r = r * 3 / 4; g = g * 2 / 3; b = b * 3 / 4; }
    else if (h >= 18) { r = r * 9 / 10; g = g * 4 / 5; b = b * 9 / 10; }
    if (world_ending == 1) { r = r * 2 / 3; g = g * 2 / 3 + 1; b = b * 3 / 4 + 2; }       /* burned: cooler, calmer sky */
    else if (world_ending == 2) { r = r + 2; b = b * 3 / 4; }                                /* kept: hotter city glow */
    glClearColor(r, g, b, 31);
}

// ---------------------------------------------------------------- boot cutscene: the town street (intro.c)
// The opening film uses the same district builder and the same people the player meets from the menu. It runs
// once at boot, before the save-slot menu, and gives the textures back when it ends.
static int town_demo_on;
void town_intro_begin(int player, int district)
{
    who_player = player;
    cur = district; dd = &DIST[cur];
    build_district();
    bgm_stop();                              // build_district starts the town song; the opening keeps its own
    town_demo_on = 1;
}
void town_intro_end(void)
{
    town_demo_on = 0;
    world_tex_free(-1);
    glClearColor(4, 4, 8, 31);
}
void town_intro_draw(int t, int total)
{
    if (!town_demo_on) return;
    const Look *me = player_look();
    float k = total > 1 ? (float)t / (float)(total - 1) : 0;
    float px = -22.0f + k * 15.0f, pz = 0.4f, pyaw = 90;             // the wrestler walks east along the main road
    float camx = -30.0f + k * 17.0f, camz = 7.5f, camh = 4.4f;       // the camera follows from the south side
    float tx = px + 3.0f, ty = 1.6f, tz = -9.0f;                     // across the road at the arena and Holo Hits
    for (int i = 0; i < nn; i++) npc_update(&N[i], i, px, pz);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    gluLookAt(camx * SC, camh * SC, camz * SC, tx * SC, ty * SC, tz * SC, 0, 1, 0);
    for (int q = 0; q < 4; q++) { glPushMatrix(); glTranslatef(QC[q][0] * SC, 0, QC[q][1] * SC); dl_draw(dl_ground[q]); glPopMatrix(1); }
    for (int i = 0; i < dd->nb; i++) {
        const Bldg *b = &dd->b[i];
        float bx = (b->x0 + b->x1) * 0.5f, bz = (b->z0 + b->z1) * 0.5f;
        glPushMatrix(); glTranslatef(bx * SC, 0, bz * SC); dl_draw(dl_bldg[i]); glPopMatrix(1);
    }
    lights_on();
    Pose pp;
    walk_pose_simple(&pp, t * 0.22f, 0.05f, 0);
    wr_lod = 1; draw_wrestler(me, px, pz, pyaw, &pp, 2);
    for (int i = 0; i < nn; i++) {
        if (!npc_out(N[i].d) || N[i].lk == me) continue;
        if (fabsf(N[i].x - camx) > 24 || fabsf(N[i].z - camz) > 24) continue;
        Pose np; walk_pose_simple(&np, N[i].walk, N[i].speed, 0);
        wr_lod = 2; draw_wrestler(N[i].lk, N[i].x, N[i].z, N[i].yaw, &np, 3 + (i & 7));
    }
    wr_lod = 0;
    sky_now();
    glFlush(0);
}
/* ---- GTA-style waypoint: one place matters at a time, drawn as a pulsing ring in the world and a gold blip
 * on the radar. 2 = bring the sample to the studio (or the road out toward it), 3 = sell dubs on the corner,
 * 1 = take down the next producer leader. */
static int exit_toward_district(int target, float *x, float *z)
{
    if (target < 0 || target >= NDIST || target == cur) return 0;
    int prev[NDIST], q[NDIST], head = 0, tail = 0;
    for (int i = 0; i < NDIST; i++) prev[i] = -2;
    prev[cur] = -1;
    for (int i = 0; i < dd->ne; i++) {
        int to = dd->e[i].to; if (to >= NDIST || prev[to] != -2) continue;
        prev[to] = cur; q[tail++] = to;
    }
    while (head < tail) {
        int u = q[head++]; if (u == target) break;
        for (int i = 0; i < DIST[u].ne; i++) {
            int to = DIST[u].e[i].to; if (to >= NDIST || prev[to] != -2) continue;
            prev[to] = u; q[tail++] = to;
        }
    }
    if (prev[target] == -2) return 0;
    int step = target;
    while (prev[step] != cur && prev[step] >= 0) step = prev[step];
    for (int i = 0; i < dd->ne; i++) if (dd->e[i].to == step) { *x = dd->e[i].x; *z = dd->e[i].z; return 1; }
    return 0;
}
static int exit_toward_tape_lab(float *x, float *z) { return exit_toward_district(0, x, z); }
static int final_warehouse_door(float *x, float *z)
{
    for (int i = 0; i < dd->nb; i++) if (dd->b[i].kind == K_FINAL) { door_pos(&dd->b[i], x, z); return 1; }
    return 0;
}
static int nearest_studio_door(float px, float pz, float *x, float *z)
{
    float bd = 1e9f; int si = -1;
    for (int i = 0; i < dd->nb; i++) {
        if (dd->b[i].kind != K_STUDIO) continue;
        float dx, dz; door_pos(&dd->b[i], &dx, &dz);
        float q = (dx - px) * (dx - px) + (dz - pz) * (dz - pz);
        if (q < bd) { bd = q; si = i; }
    }
    if (si < 0) return 0;
    door_pos(&dd->b[si], x, z);
    return 1;
}
static void objective_update(float px, float pz)
{
    int d = cur; if (d < 0 || d >= NDIST) d = 0;
    int kind = OBJ_NONE; float bx = 0, bz = 0;
    if (ec_sample_val > 0) {                           /* a sample on the deck: press it at the nearest studio */
        if (nearest_studio_door(px, pz, &bx, &bz)) kind = OBJ_PRESS;
        else if (exit_toward_tape_lab(&bx, &bz)) kind = OBJ_ROUTE;
    } else if (ec_cursed > 0 || ec_plain > 0) {        /* dubs in the bag: nearest corner buyer */
        float ax = st_buy_x[d][0] - px, az = st_buy_z[d][0] - pz, b0 = ax * ax + az * az;
        float cx2 = st_buy_x[d][1] - px, cz2 = st_buy_z[d][1] - pz, b1 = cx2 * cx2 + cz2 * cz2;
        int k = b1 < b0 ? 1 : 0;
        bx = st_buy_x[d][k]; bz = st_buy_z[d][k]; kind = OBJ_SELL;
    } else if (street_fresh_body(px, pz, &bx, &bz)) {         /* a fresh murder to record before hunting the next producer */
        kind = OBJ_RECORD;
    } else if (street_gang_target(px, pz, &bx, &bz) > 0) {   /* next producer leader whose master is not taken */
        kind = OBJ_LEADER;
    } else if (ec_masters == 0xff && !world_ending) {        /* all eight tapes: the Riverside final warehouse */
        if (cur == 5 && final_warehouse_door(&bx, &bz)) kind = OBJ_FINAL;
        else if (exit_toward_district(5, &bx, &bz)) kind = OBJ_ROUTE;
    } else {
        int nm = street_story_master();
        if (nm >= 0 && MASTERS[nm].dist != d && exit_toward_district(MASTERS[nm].dist, &bx, &bz)) kind = OBJ_LEADER;
        else if (nearest_studio_door(px, pz, &bx, &bz)) kind = OBJ_PRESS;
        else if (exit_toward_tape_lab(&bx, &bz)) kind = OBJ_ROUTE;
    }
    obj_kind = kind; obj_x = bx; obj_z = bz;
}
static void objective_draw(float camx, float camz, float scy, float ccy)
{
    if (obj_kind == OBJ_NONE) return;
    float dx = obj_x - camx, dz = obj_z - camz;
    if (dx * dx + dz * dz > 900.0f || !in_view(dx, dz, scy, ccy, 3.0f)) return;
    int cr = 250, cg = 210, cb = 50;                   /* leader / road out: gold */
    if (obj_kind == OBJ_SELL) { cr = 60; cg = 240; cb = 90; }          /* sell: green */
    else if (obj_kind == OBJ_PRESS) { cr = 250; cg = 150; cb = 40; }   /* press: amber */
    else if (obj_kind == OBJ_RECORD) { cr = 250; cg = 30; cb = 90; }  /* fresh body: red */
    else if (obj_kind == OBJ_FINAL) { cr = 255; cg = 110; cb = 50; }   /* final warehouse: fire orange */
    float r = 1.05f + 0.12f * (float)((frame >> 3) & 3);
    glPushMatrix();
    glTranslatef(obj_x * SC, 0, obj_z * SC);
    glPolyFmt(POLY_ALPHA(24) | POLY_CULL_NONE | POLY_ID(32));
    box(-r, 0.03f, -0.10f, r, 0.10f, 0.10f, cr, cg, cb);
    box(-0.10f, 0.03f, -r, 0.10f, 0.10f, r, cr, cg, cb);
    glPolyFmt(POLY_ALPHA(16) | POLY_CULL_NONE | POLY_ID(32));
    box(-0.09f, 0.0f, -0.09f, 0.09f, 2.2f, 0.09f, cr, cg, cb);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
    glPopMatrix(1);
}

/* The final night in the Riverside warehouse: a staged room with eight tapes, then the one choice that
 * ends the story. Burn the tapes (calm street, no curse bonus) or keep the game going (full fear, double
 * prices). The choice is saved in the street block and changes the sky, ambience, NPC hints and prices. */
static void run_final_night(void)
{
    int phase = 0, sel = 0, chosen = 0, t = 0;
    final_night = 1;
    bgm_stop();
    while (1) {
        input_scan();
        u32 k = keys_down();
        if (phase == 0) {
            if (t > 150 || (k & (KEY_A | KEY_START))) { phase = 1; t = 0; sfx(SFX_UI); }
        } else if (phase == 1) {
            if (k & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT)) { sel ^= 1; sfx(SFX_UI); }
            if (k & KEY_A) {
                chosen = sel == 0 ? 1 : 2;
                world_ending = chosen; final_night = chosen + 1;
                econ_set_ending(chosen); game_save();
                phase = 2; t = 0; sfx(chosen == 1 ? SFX_SLAM : SFX_COIN);
            }
        } else {
            if (t > 190 || (k & (KEY_A | KEY_B | KEY_START))) break;
        }
        u16 *fb = ui_back;
        for (int y = 0; y < 192; y++) {
            int r, g, b;
            if (phase == 2 && chosen == 1) { r = 16 + y / 14; g = 3 + y / 28; b = 2; }
            else if (phase == 2) { r = 4 + y / 60; g = 5 + y / 26; b = 9 + y / 22; }
            else { r = 9 + y / 26; g = 2 + y / 90; b = 4 + y / 40; }
            fill_rect(fb, 0, y, 256, y + 1, RGB15(r > 31 ? 31 : r, g > 31 ? 31 : g, b > 31 ? 31 : b));
        }
        /* warehouse beams and a few dusty windows */
        fill_rect(fb, 0, 0, 256, 23, RGB15(5, 2, 6)); fill_rect(fb, 0, 23, 256, 25, RGB15(28, 18, 6));
        for (int i = 0; i < 5; i++) fill_rect(fb, 14 + i * 54, 26, 20 + i * 54, 168, RGB15(7, 4, 7));
        for (int i = 0; i < 4; i++) { int fx = 34 + i * 54; int fl = ((t + i * 5) / 4) & 1; fill_rect(fb, fx, 82 - fl, fx + 4, 90 + fl, RGB15(31, 16, 4)); fill_rect(fb, fx + 1, 80 - fl, fx + 3, 86, RGB15(31, 27, 12)); }
        draw_text(fb, font_ui_bin, 8, 7, "RIVERSIDE WAREHOUSE", RGB15(28, 22, 10));
        draw_text_fit(fb, font_ui_bin, 185, 7, "THE LAST PRESSING", RGB15(20, 18, 22), 130);
        if (phase == 0) {
            draw_text_fit(fb, font_big_bin, 128, 38, "THE LAST NIGHT", RGB15(31, 22, 12), 230);
            draw_text_c(fb, font_ui_bin, 128, 58, "EIGHT TAPES ON THE TABLE.", RGB15(29, 29, 31));
            draw_text_c(fb, font_ui_bin, 128, 70, "EVERY CREW IN MEMPHIS IS LISTENING.", RGB15(22, 22, 28));
            for (int i = 0; i < 8; i++) {
                int cx = 32 + (i % 4) * 48, cy = 102 + (i / 4) * 28;
                fill_rect(fb, cx, cy, cx + 38, cy + 22, RGB15(18, 14, 10));
                fill_rect(fb, cx, cy, cx + 38, cy + 3, RGB15(228 >> 3, 180 >> 3, 74 >> 3));
                fill_rect(fb, cx + 4, cy + 8, cx + 34, cy + 18, RGB15(24, 20, 16));
                fill_rect(fb, cx + 9, cy + 10, cx + 14, cy + 14, RGB15(18, 14, 12)); fill_rect(fb, cx + 24, cy + 10, cx + 29, cy + 14, RGB15(18, 14, 12));
                fill_rect(fb, cx + 13, cy + 11, cx + 25, cy + 13, RGB15(160 >> 3, 124 >> 3, 52 >> 3));
            }
            draw_text_c(fb, font_ui_bin, 128, 178, "A: CONTINUE", RGB15(22, 22, 28));
        } else if (phase == 1) {
            draw_text_fit(fb, font_big_bin, 128, 32, "EIGHT TAPES. ONE CHOICE.", RGB15(31, 24, 12), 240);
            for (int i = 0; i < 2; i++) {
                int y0 = 60 + i * 52, on = sel == i;
                fill_rect(fb, 12, y0, 244, y0 + 44, on ? RGB15(28, 16, 6) : RGB15(8, 5, 9));
                if (on) { fill_rect(fb, 12, y0, 244, y0 + 2, RGB15(31, 22, 8)); fill_rect(fb, 12, y0 + 42, 244, y0 + 44, RGB15(31, 22, 8)); }
                draw_text(fb, font_big_bin, 24, y0 + 7, i == 0 ? "BURN THE TAPES" : "KEEP THE GAME GOING", on ? RGB15(31, 30, 24) : RGB15(19, 18, 22));
                draw_text_fit(fb, font_ui_bin, 128, y0 + 26, i == 0 ? "THE CURSE ENDS. THE BLOCK SLEEPS." : "PRICES DOUBLE. THE CREWS STAY AWAKE.", on ? RGB15(30, 22, 14) : RGB15(16, 15, 19), 216);
            }
            draw_text_c(fb, font_ui_bin, 128, 178, "UP/DOWN: PICK   A: CHOOSE", RGB15(22, 22, 28));
        } else if (chosen == 1) {
            /* fire and ash: the curse ends as a trade, not a monster */
            for (int i = 0; i < 18; i++) {
                int x = (i * 37 + 13) % 248, y = 150 - ((t * 2 + i * 17) % 118);
                fill_rect(fb, x, y, x + 5, y + 2, (i & 1) ? RGB15(31, 18, 4) : RGB15(28, 8, 4));
            }
            draw_text_fit(fb, font_big_bin, 128, 38, "THE TRUTH", RGB15(31, 24, 12), 230);
            draw_text_c(fb, font_ui_bin, 128, 82, "THE TAPES BURN.", RGB15(31, 31, 31));
            draw_text_c(fb, font_ui_bin, 128, 98, "THE CURSE WAS ALWAYS A HUSTLE.", RGB15(27, 23, 18));
            draw_text_c(fb, font_big_bin, 128, 118, "THE BLOCK SLEEPS.", RGB15(22, 26, 30));
            draw_text_c(fb, font_ui_bin, 128, 178, "A: RETURN TO THE STREET", RGB15(22, 22, 28));
        } else {
            /* neon, cash and full heat: the hustle keeps the whole city awake */
            for (int i = 0; i < 12; i++) { int x = 18 + (i * 19) % 220, y = 150 - ((t * 3 + i * 23) % 116); fill_rect(fb, x, y, x + 2, y + 8, (i & 1) ? RGB15(10, 28, 14) : RGB15(28, 22, 6)); }
            draw_text_fit(fb, font_big_bin, 128, 38, "THE KING", RGB15(31, 26, 8), 230);
            draw_text_c(fb, font_ui_bin, 128, 82, "THE HUSTLE GOES ON.", RGB15(31, 31, 31));
            draw_text_c(fb, font_ui_bin, 128, 98, "STREET PRICES DOUBLE.", RGB15(14, 28, 16));
            draw_text_c(fb, font_big_bin, 128, 118, "THE CREWS STAY AWAKE.", RGB15(31, 18, 12));
            draw_text_c(fb, font_ui_bin, 128, 178, "A: RETURN TO THE STREET", RGB15(22, 22, 28));
        }
        ui_flip(sub);
        swiWaitForVBlank();
        t++;
    }
}

/* GTA-style street date: $40 buys full health and FEAR, and two dates make a hooker trust you.
 * A trusted girl starts the pimping quest; each later trusted girl joins the crew (up to 5 others). */
static void hooker_date(int i)
{
    int slot = hooker_slot(N[i].d);
    if (slot < 0) return;
    if (money < 40) { life_say("SHE WANTS $40. YOU DO NOT HAVE IT."); sfx(SFX_BELL); return; }
    money -= 40;
    street_heal();
    int d = cur; if (d < 0 || d >= NDIST) d = 0;
    if (ec_fear[d] < 5) econ_set_fear(d, ec_fear[d] + 1);
    sfx(SFX_COIN);
    char msg[64];
    if (hooker_trust[slot] < 2) {
        hooker_trust[slot]++;
        int crew = pimp_crew_count();
        if (hooker_trust[slot] >= 2) {
            if (crew == 1) snprintf(msg, sizeof msg, "PIMPING QUEST STARTED. SHE IS YOUR FIRST GIRL.");
            else snprintf(msg, sizeof msg, "SHE JOINED YOUR CREW. CREW %d/6.", crew);
        } else {
            snprintf(msg, sizeof msg, "DATE $40. HP FULL. FEAR UP. TRUST %d/2.", hooker_trust[slot]);
        }
    } else {
        snprintf(msg, sizeof msg, "DATE $40. HP FULL. CREW %d/6. SAFE %d/3.", pimp_crew_count(), pimp_safe);
    }
    game_save();
    life_say(msg);
}

void world_run(u16 *subfb, int player)
{
    sub = subfb;
    who_player = player;
    cur = 0;
#ifdef WORLD_START_DISTRICT
    cur = WORLD_START_DISTRICT;                     // test hook: boot straight into one district
#else
    { int rd = street_resume_district(); if (rd >= 0) cur = rd; }   // a loaded save resumes in its district
#endif
    dd = &DIST[cur];
    studio_boot();                                   /* the Crypt Studio sound bank shared with the block soundtrack */
    build_district();
    phone_static();
    street_init(); street_enter_district(cur); street_restore_gang();   /* the fresh spawn, then the saved crew back over it */
    const Look *me = player_look();
    float px = dd->sx, pz = dd->sz, pyaw = 180, walk = 0, speed = 0;
    { float rx, rz, ryaw; if (street_resume_place(&rx, &rz, &ryaw)) { px = rx; pz = rz; pyaw = ryaw; } }   // and at its spot
    float camyaw = pyaw;
    talk_npc = -1; prompt_door = -1; prompt_exit = -1;
    in_car = 0; near_car = 0; car_park();
    if (cur == 0 && econ_has(EC_GEAR_CAR)) { car.x = -28.0f; car.z = 7.5f; car.a = 90; car.speed = 0; }   /* bought CAR: parked by the TAPE LAB */
    if (car_pend && cur == street_resume_district()) { car.x = car_px; car.z = car_pz; car.a = car_pa; car.speed = 0; }   /* the saved car spot */
    car_pend = 0;
#ifdef WORLD_START_CLOCK
    clock_min = WORLD_START_CLOCK;                  // test hook: start the day at a set time
#endif
#ifdef WORLD_START_CAR
    car.z = 0; car.a = 180; in_car = 1;            // test hook: at the wheel, on the north road, facing its end
#endif
#ifdef WORLD_HIT_TEST
    /* test hook: the car is doing about 45 mph and the nearest person is right in front of it */
    in_car = 1; car.a = 0; car.speed = 0.34f;
    { int near = 0; float bd = 1e9f;
      for (int i = 0; i < nn; i++) { float dx = N[i].x - px, dz = N[i].z - pz, d2 = dx * dx + dz * dz; if (d2 < bd) { bd = d2; near = i; } }
      car.x = N[near].x; car.z = N[near].z + 1.6f; car.a = 180; }
    car_hit_people();
#endif
#ifdef WORLD_START_DOOR
    px = -21; pz = -9.4f; pyaw = 180;               // test hook: on the mat outside the ICW Arena door
#endif
#ifdef WORLD_START_FRIEND
    for (int di = 0; di < NDIST; di++) for (int ni = 0; ni < DIST[di].nn; ni++) npc_pts_set(&DIST[di].n[ni], WORLD_START_FRIEND);
#endif
#ifdef WORLD_START_DRINKS
    drinks = WORLD_START_DRINKS;                   // test hook: a wrestler who has had a few
#endif
#ifdef WORLD_START_PARTNER
    dating = (signed char)WORLD_START_PARTNER; movein = (signed char)WORLD_START_PARTNER;
    apartment = 1; money = 500; owned |= (u16)(BIT(SHOP_FOOD) | BIT(SHOP_JEWELRY)); food_days = 7;
#endif
#ifdef WORLD_START_PX
    px = WORLD_START_PX; pz = WORLD_START_PZ;      // test hook: stand at a point, e.g. in front of a rental door
#endif
#ifdef WORLD_START_MONEY
    money = WORLD_START_MONEY;                      // test hook: enough cash for a deposit
#endif
#ifdef WORLD_START_TALK
    talk_npc = WORLD_START_TALK; talk_line = 0; talk_chars = 0; talk_stage = TS_LINES; talk_sel = 0; talk_ans = 0; talk_warm = 0; talk_mask = 0; talk_delta = 0;
#endif
#ifdef WORLD_START_ASK
    talk_stage = TS_ASK;                            // test hook: straight to the person's question
#endif
#ifdef WORLD_START_TOPIC
    talk_stage = TS_ASK2;                           // test hook: straight to the personality question
#endif
    if (talk_npc >= 0) talk_begin(N[talk_npc].d);  // roll the offer or Hemavati flirt for this conversation
    station = phonk_radio_on() ? 1 : 0; station_apply();
    dcard_t = 160; dcard_d = cur; pop_t = 0; amb_t = 200;
    world_fog(1);
    int quit = 0;
    w_npc0 = &N[0];                                 /* keeps the probe hook linked (read by north_replan_probe.py) */
    int event_t = 1200 + (rand() & 511);           // frames until a crew rolls up on the player (once a chapter is on)

    while (!quit) {
        frame++;
        input_scan();
        u32 kd = keys_down(), kh = keys_held();
        world_near_hooker = world_near_dice = world_near_npc = -1;
        int card_was = street_overlay();                          /* WASTED / BUSTED banner: the pad waits until it clears */
        int street_can = talk_npc < 0 && prompt_door < 0 && prompt_exit < 0 && show_msg_t <= 0;
        street_update(kd, kh, &px, &pz, &pyaw, cur, street_can, in_car, blocked);
        objective_update(px, pz);
        if ((frame & 31) == 0) life_advance(1);   /* one game minute every half second: an hour is 32 s */
        /* Pimping quest: the crew turns cash over while you work on your rap career. Clean payouts (HEAT 0)
         * build the safe streak; 3 safe payouts in a row buy jewelry, then a suit, then a cash bonus.
         * A BUSTED or any HEAT at payout time resets the safe streak. */
        {
            static int pimp_pay_t = 900, pimp_bust_seen = -1;
            if (pimp_bust_seen < 0) pimp_bust_seen = st_busted;
            else if (st_busted != pimp_bust_seen) {
                pimp_bust_seen = st_busted;
                if (pimp_crew_count() > 0) { pimp_safe = 0; life_say("THE CREW GOT HARASSED WHILE YOU WERE BUSTED."); }
            }
            if (pimp_crew_count() == 0) pimp_pay_t = 900;
            else if (--pimp_pay_t <= 0) {
                pimp_pay_t = 900;
                int n = pimp_crew_count(), cash = n * 8;
                money += cash;
                char pb[64];
                if (ec_heat == 0) {
                    if (pimp_safe < 3) pimp_safe++;
                    if (pimp_safe >= 3) {
                        pimp_safe = 0;
                        if (!pimp_jewel) {
                            pimp_jewel = 1;
                            int d = cur; if (d < 0 || d >= NDIST) d = 0;
                            if (ec_fear[d] < 5) econ_set_fear(d, ec_fear[d] + 1);
                            snprintf(pb, sizeof pb, "CREW BOUGHT YOU JEWELRY. FEAR UP.");
                        } else if (!pimp_suit) {
                            pimp_suit = 1;
                            snprintf(pb, sizeof pb, "CREW BOUGHT YOU A SUIT. LOOK SHARP.");
                        } else {
                            money += 40;
                            snprintf(pb, sizeof pb, "CREW BOUGHT YOU A GIFT: $40 BONUS.");
                        }
                        game_save();
                    } else {
                        snprintf(pb, sizeof pb, "CREW EARNED $%d. SAFE %d/3.", cash, pimp_safe);
                    }
                } else {
                    pimp_safe = 0;
                    snprintf(pb, sizeof pb, "CREW EARNED $%d. HEAT UP - NO GIFT.", cash);
                }
                life_say(pb);
            }
        }
        if (kd & KEY_SELECT) life_note_t = 0;              /* put the message away */
        int run = (kh & KEY_B) != 0, redraw = 0;   /* B runs (GTA style), R fires, L changes weapon */
        if (card_was || street_overlay()) redraw = 1;
        if (dcard_t > 0) { dcard_t--; redraw = 1; }
        if (pop_t > 0) { pop_t--; redraw = 1; }

        if (talk_npc >= 0) {
            const NpcDef *d = N[talk_npc].d;
            if (talk_stage == TS_HUB) {                                /* pick a topic */
                int n = talk_nopt(d);
                if (kd & KEY_UP) talk_sel = (talk_sel + n - 1) % n;
                if (kd & KEY_DOWN) talk_sel = (talk_sel + 1) % n;
                if (kd & KEY_B) talk_npc = -1;
                else if (kd & KEY_A) {
                    if (talk_sel == 0) { talk_stage = TS_ASK; talk_sel = 0; sfx(SFX_UI); }
                    else if (talk_sel == 1) { talk_stage = TS_ASK2; talk_sel = 0; sfx(SFX_UI); }
                    else if (talk_sel == 2) { snprintf(talk_buf, sizeof talk_buf, "%s", talk_hint_reply(d)); talk_delta = 0; talk_stage = TS_REPLY; talk_chars = 0; sfx(SFX_UI); }
                    else { talk_apply_extra(d, extra_at(d, talk_sel - 3)); talk_stage = TS_REPLY; talk_chars = 0; game_save(); }
                }
            } else if (talk_stage == TS_ASK || talk_stage == TS_ASK2) { /* pick an answer */
                if (kd & KEY_UP) talk_sel = (talk_sel + 2) % 3;
                if (kd & KEY_DOWN) talk_sel = (talk_sel + 1) % 3;
                if (kd & KEY_B) { talk_stage = TS_HUB; talk_sel = 0; }
                else if (kd & KEY_A) {
                    if (talk_stage == TS_ASK) talk_apply_main(d, talk_sel); else talk_apply_second(d, talk_sel);
                    talk_stage = TS_REPLY; talk_chars = 0; game_save();
                }
            } else {
                const char *line = talk_stage == TS_REPLY ? talk_reply_text(d) : talk_line_text(d);
                int len = strlen(line);
                if (talk_chars < len) talk_chars++;
                if (kd & KEY_A) {
                    if (talk_chars < len) talk_chars = len;
                    else if (talk_stage == TS_REPLY) { talk_stage = TS_HUB; talk_sel = 0; }
                    else if (talk_line >= 4) { talk_stage = TS_HUB; talk_sel = 0; }
                    /* an empty fourth line is skipped, so the hub opens right after the last thing they say */
                    else if (++talk_line >= 4 || !d->lines[talk_line][0]) {
                        if (d->warm && !talk_warm && npc_pts(d) >= 3) { talk_warm = 1; talk_line = 4; talk_chars = 0; }
                        else { talk_stage = TS_HUB; talk_sel = 0; }
                    } else talk_chars = 0;
                } else if (kd & KEY_B) talk_npc = -1;
            }
            speed = 0; redraw = 1;
        } else if (prompt_door >= 0) {
            if (kd & KEY_B) prompt_door = -1;
            if (kd & KEY_A) {
                const Bldg *b = &dd->b[prompt_door];
                float dx, dz; door_pos(b, &dx, &dz);
                if (b->kind == K_STUDIO) {
                    /* the Crypt Studio: the music workstation opens behind the red door, then the block is
                     * rebuilt and the track you just worked on is on the street with you */
                    prompt_door = -1; redraw = 1;
                    bgm_stop();
                    world_tex_free(-1);
                    world_fog(0);
                    glClearColor(2, 1, 4, 31);
                    studio_run(sub, player);
                    build_district();
                    world_fog(1);
                    phonk_radio(1);                 /* the track you just worked on goes on the block radio */
                    bgm_start(dd->bgm);
                    station = 1; pop_t = 110; pop_kind = 2;
                    px = dx; pz = dz + (b->face == 0 ? 2.2f : -2.2f); pyaw = b->face == 0 ? 0 : 180;
                } else if (b->kind == K_SHOP) {
                    /* a real shop interior: counter buyer (kind 0) or record shop with studio gear (kind 1) */
                    prompt_door = -1; redraw = 1;
                    bgm_stop();
                    world_tex_free(-1);
                    world_fog(0);
                    glClearColor(2, 1, 4, 31);
                    shop_run(sub, b->arg, b->name);
                    build_district();
                    world_fog(1);
                    phonk_radio(1);
                    bgm_start(dd->bgm);
                    station = 1; pop_t = 110; pop_kind = 2;
                    px = dx; pz = dz + (b->face == 0 ? 2.2f : -2.2f); pyaw = b->face == 0 ? 0 : 180;
                } else if (b->kind == K_ROOM) {
                    /* club interiors: THE PALOMINO (13) or CRYSTAL PALACE / JUKE JOINT (30) */
                    prompt_door = -1; redraw = 1;
                    bgm_stop();
                    world_tex_free(-1);
                    world_fog(0);
                    glClearColor(2, 1, 4, 31);
                    int ndim = night_dim; night_dim = 0;
                    room_run(sub, player, b->arg, b->name);
                    night_dim = ndim;
                    build_district();
                    world_fog(1);
                    phonk_radio(1);
                    bgm_start(dd->bgm);
                    station = 1; pop_t = 110; pop_kind = 2;
                    px = dx; pz = dz + (b->face == 0 ? 2.2f : -2.2f); pyaw = b->face == 0 ? 0 : 180;
                    talk_npc = -1; prompt_door = -1; prompt_exit = -1;
                } else if (b->kind == K_GAMBLE) {
                    /* back-room gambling: DICE HOUSE (0) or POKER ROOM (1) */
                    prompt_door = -1; redraw = 1;
                    bgm_stop();
                    world_tex_free(-1);
                    world_fog(0);
                    glClearColor(2, 1, 4, 31);
                    gamble_run(sub, b->arg, b->name);
                    build_district();
                    world_fog(1);
                    phonk_radio(1);
                    bgm_start(dd->bgm);
                    station = 1; pop_t = 110; pop_kind = 2;
                    px = dx; pz = dz + (b->face == 0 ? 2.2f : -2.2f); pyaw = b->face == 0 ? 0 : 180;
                    talk_npc = -1; prompt_door = -1; prompt_exit = -1;
                } else if (b->kind == K_FINAL) {
                    prompt_door = -1; redraw = 1;
                    if (ec_masters == 0xff && !world_ending) {
                        bgm_stop(); world_tex_free(-1); world_fog(0); glClearColor(2, 1, 4, 31);
                        run_final_night();
                        build_district(); world_fog(1); phonk_radio(1); bgm_start(dd->bgm);
                        station = 1; pop_t = 110; pop_kind = 2;
                        px = dx; pz = dz + (b->face == 0 ? 2.2f : -2.2f); pyaw = b->face == 0 ? 0 : 180;
                        talk_npc = -1; prompt_door = -1; prompt_exit = -1;
                        dcard_t = 160; dcard_d = cur;
                        life_say(world_ending == 1 ? "THE TAPES BURNED. THE BLOCK SLEEPS." : "THE HUSTLE IS KING. PRICES ARE DOUBLE.");
                    } else if (ec_masters == 0xff) {
                        strcpy(show_msg, "THE LAST PRESSING IS OVER"); show_msg_t = 170; sfx(SFX_BELL);
                    } else {
                        strcpy(show_msg, "EIGHT TAPES OPEN THIS DOOR"); show_msg_t = 170; sfx(SFX_BELL);
                    }
                } else {
                    strcpy(show_msg, "NAILED SHUT FROM OUTSIDE");
                    show_msg_t = 170; sfx(SFX_BELL); prompt_door = -1; redraw = 1;
                }
            }
            speed = 0; redraw = 1;
        } else if (prompt_exit >= 0) {
            const Exit *e = &dd->e[prompt_exit];
            if (kd & KEY_B) prompt_exit = -1;
            else if ((kd & KEY_A) && e->need && !unlocks[e->need - 1]) { sfx(SFX_BELL); redraw = 1; }   // locked gate: no trip
            else if ((kd & KEY_A) && e->to != 255) {
                cur = e->to; dd = &DIST[cur]; px = e->ax; pz = e->az;
                pyaw = (fabsf(pz) > fabsf(px)) ? (pz > 0 ? 180.0f : 0.0f) : (px > 0 ? 270.0f : 90.0f);   /* face into the new street */
                camyaw = pyaw;
                build_district(); phone_static(); street_enter_district(cur); prompt_exit = -1;
                in_car = 0; car_park();
                street_place(px, pz); game_save();        /* the arrival is the new checkpoint */
                dcard_t = 160; dcard_d = cur; station = 0; station_apply();
            } else if (kd & KEY_A) { sfx(SFX_BELL); prompt_exit = -1; }
            speed = 0; redraw = 1;
        } else if (in_car) {
            /* driving: the pad drives the Regal, the camera sits behind the car, the player is in the seat */
            near_tcar = -1;
            if (kd & KEY_START) { if (pause_menu(player)) quit = 1; station = phonk_radio_on() ? 1 : (bgm_now() < 0 ? 2 : 0); redraw = 1; }
            if (kd & KEY_L) { station_switch(); redraw = 1; }    /* L: next station (K-BLK, SIGIL TAPE, off) */
            if (kd & KEY_SELECT) { sfx(SFX_BELL); horn_t = 16; redraw = 1; }   /* SELECT: horn */
            if (kd & KEY_A) {                                   /* step out on the driver's side */
                leave_car(&px, &pz);
                redraw = 1;
                if (station != 0) { station = 0; station_apply(); }   /* on foot the block radio takes over */
            } else {
                float gas = (kh & KEY_UP) ? 1.0f : 0.0f, brake = (kh & KEY_DOWN) ? 1.0f : 0.0f;
                float steer = ((kh & KEY_LEFT) ? 1.0f : 0.0f) - ((kh & KEY_RIGHT) ? 1.0f : 0.0f);
                car_step(gas, brake, steer);
                car_hit_people();                               /* anyone in front of the bonnet goes down */
                if (kh & KEY_R) street_car_fire(car.x, car.z, car.a);   /* R: drive-by, aimed at the nearest crew */
                road_travel();                                  /* the end of the road loads its second place */
                px = car.x; pz = car.z; pyaw = car.a;
                near_car = 0; redraw = 1;
            }
        } else {
            if (kd & KEY_START) { if (pause_menu(player)) quit = 1; station = phonk_radio_on() ? 1 : (bgm_now() < 0 ? 2 : 0); redraw = 1; }
            /* The pad walks and turns the view: UP walks the way you look, DOWN backs up, and LEFT and RIGHT
             * turn your point of view (and so the walking line) left and right. Turning used to be impossible:
             * the view was fixed until the car drove or a new place loaded. */
            if (kh & KEY_LEFT) camyaw += 2.2f;
            if (kh & KEY_RIGHT) camyaw -= 2.2f;
            float pu = ((kh & KEY_UP) ? 1.0f : 0.0f) - ((kh & KEY_DOWN) ? 1.0f : 0.0f);
            float fx0 = sinf(camyaw / 57.3f), fz0 = cosf(camyaw / 57.3f);
            float dx = fx0 * pu, dz = fz0 * pu;
            speed = 0;
            if (dx || dz) {
                float l = sqrtf(dx * dx + dz * dz), sp = run ? 0.095f : 0.05f;
                if (drunk_level()) sp *= 0.82f;                 /* a couple of drinks: slower, and stronger */
                float nx = px + dx / l * sp, nz = pz + dz / l * sp;
                if (!blocked(nx, pz) && !foot_car_blocked(nx, pz)) px = nx;
                if (!blocked(px, nz) && !foot_car_blocked(px, nz)) pz = nz;
                float ty = atan2f(dx, dz) * 57.3f, d2 = ty - pyaw;
                while (d2 > 180) d2 -= 360;
                while (d2 < -180) d2 += 360;
                pyaw += d2 * 0.3f;
                speed = sp; walk += run ? 0.32f : 0.2f;
                if (((int)(walk / 3.14f)) != ((int)((walk - (run ? 0.32f : 0.2f)) / 3.14f))) sfx(SFX_STEP);
            }
            // walking onto a doormat or up to a bus stop opens its prompt straight away; A works too
            int nd = -1, ne = -1;
            for (int i = 0; i < dd->nb; i++) { float ddx, ddz; door_pos(&dd->b[i], &ddx, &ddz); float ex = ddx - px, ez = ddz - pz; if (ex * ex + ez * ez < 4.0f) nd = i; }   /* a wide door still answers */
            for (int i = 0; i < dd->ne; i++) { float ex = dd->e[i].x - px, ez = dd->e[i].z - pz; if (ex * ex + ez * ez < 3.0f) ne = i; }
            static int armed = 1;
            if (nd < 0 && ne < 0) armed = 1;
            float cq;
            { float dcx = car.x - px, dcz = car.z - pz; cq = dcx * dcx + dcz * dcz; near_car = cq < 7.0f; }
            near_tcar = -1;
            { float tb = 7.0f; for (int i = 0; i < 2; i++) { if (!tcar[i].on) continue; float ex2 = tcar[i].x - px, ez2 = tcar[i].z - pz, q2 = ex2 * ex2 + ez2 * ez2; if (q2 < tb) { tb = q2; near_tcar = i; } }
              if (near_tcar >= 0 && near_car && cq <= tb) near_tcar = -1; }       /* nearest car wins */
            /* street nightlife prompts: nearest hooker or the dice crate */
            { float hb = 6.25f, db = 6.25f, nb = 6.25f;
              for (int i = 0; i < nn; i++) {
                if (N[i].down) continue;
                float ex2 = N[i].x - px, ez2 = N[i].z - pz, q2 = ex2 * ex2 + ez2 * ez2;
                if (N[i].d->act == 6 && q2 < hb) { hb = q2; world_near_hooker = i; }
                if (N[i].d->act == 2 && q2 < db) { db = q2; world_near_dice = i; }
                if (N[i].d->act != 6 && N[i].d->act != 2 && q2 < nb) { nb = q2; world_near_npc = i; }
              }
            }
            if ((kd & KEY_A) && world_near_hooker >= 0 && nd < 0 && ne < 0) hooker_date(world_near_hooker);
            else if ((kd & KEY_A) && world_near_dice >= 0 && nd < 0 && ne < 0) {
                talk_npc = -1; prompt_door = -1; prompt_exit = -1; redraw = 1;
                gamble_street_dice(sub);
                redraw = 1;
            }
            else if (kd & KEY_A) {
                if (nd >= 0) prompt_door = nd;
                else if (ne >= 0) prompt_exit = ne;
                else if (world_near_npc >= 0) {                          /* people and doors win over a car passing by */
                    talk_npc = world_near_npc; talk_line = 0; talk_chars = 0; talk_stage = TS_LINES;
                    talk_sel = 0; talk_ans = 0; talk_warm = 0; talk_mask = 0; talk_delta = 0;
                    talk_begin(N[talk_npc].d); sfx(SFX_UI); redraw = 1;
                }
                else if (near_tcar >= 0) jack_car(near_tcar);   /* GTA: steal any other car */
                else if (near_car) { in_car = 1; car.speed = 0; near_car = 0; near_tcar = -1; talk_npc = -1; prompt_door = -1; prompt_exit = -1; pop_t = 110; pop_kind = station + 1; sfx(SFX_UI); }
            } else if (armed && (dx || dz)) {
                if (nd >= 0) { prompt_door = nd; armed = 0; }
                else if (ne >= 0) { prompt_exit = ne; armed = 0; }
            }
        }
        for (int i = 0; i < nn; i++) npc_update(&N[i], i, px, pz);
        robes_update(px, pz);
        traffic_step(px, pz);
        foot_cops_update(px, pz);
        if (horn_t > 0) horn_t--;
        if (crash_t > 0) crash_t--;
        if (--amb_t <= 0) { amb_t = 220 + (rand() & 255); ambient_sound(); }

        /* Street events: once a chapter is under way the block's crew comes looking for you now and then. */
        if (street_can && !in_car && street_mission_active()) {
            if (--event_t <= 0) {
                event_t = 1500 + (rand() & 1023);
                if (street_ambush(px, pz, cur) > 0) { life_say("A CREW ROLLED UP ON YOU. R: FIRE  L: GUN  B: RUN."); sfx(SFX_BELL); }
            }
        } else if (event_t < 600) event_t = 600;
        /* the MPD (GTA wanted rules): a patrol car drifts down the road; at 2+ stars it turns and chases you,
         * stays on you while you are in sight, busts you up close, and loses a star when you break away */
        if (street_heat() >= 2 && !cop_on && cop_t > 240) cop_t = 240;      /* fast response once the heat is on */
        if (--cop_t <= 0 && !cop_on) {
            cop_on = 1; cop_dir = rand() & 1; cop_mode = 0; cop_lost_t = 0;
            if (dd->ground == 1) { cop_x = cop_dir ? -36.0f : 36.0f; cop_z = 18.0f; cop_a = cop_dir ? 90.0f : 270.0f; }
            else { cop_x = cop_dir ? 1.9f : -1.9f; cop_z = cop_dir ? -36.0f : 36.0f; cop_a = cop_dir ? 0.0f : 180.0f; }
            cop_lsx = px; cop_lsz = pz;
            cop_t = 1800 + (rand() & 1023);
        }
        if (cop_bust_cd > 0) cop_bust_cd--;
        if (cop_on) {
            float qx = px - cop_x, qz = pz - cop_z, qd = sqrtf(qx * qx + qz * qz);
            int seen = street_heat() >= 2 && qd < 28.0f;                        /* in sight: within 28 m at 2+ stars */
            if (street_heat() < 2 && cop_mode == 1) { cop_mode = 0; cop_lost_t = 0; cop_on = 0; }   /* heat gone: squad leaves */
            if (cop_on && street_heat() >= 2) {
                if (cop_mode == 0) { cop_mode = 1; cop_lost_t = 0; cop_lsx = px; cop_lsz = pz; }     /* sent after you */
                if (seen) { cop_lost_t = 0; street_heat_keep(); cop_lsx = px; cop_lsz = pz; }        /* keep the stars, mark last seen */
                else if (++cop_lost_t > 360) {                                  /* 6 s out of sight: one star off, squad leaves */
                    econ_heat_decay(); cop_lost_t = 0; cop_mode = 0; cop_on = 0; cop_t = 1200;
                    life_say("YOU LOST THE MPD. ONE STAR OFF.");
                    redraw = 1;
                }
            }
            if (cop_on && cop_mode == 1) {
                /* chase: steer at the player while in sight; out of sight drive to the last place he was seen */
                float tx = seen ? px : cop_lsx, tz = seen ? pz : cop_lsz;
                float ddx = tx - cop_x, ddz = tz - cop_z, dd = sqrtf(ddx * ddx + ddz * ddz);
                if (dd > 0.6f) {
                    float want = atan2f(ddx, ddz) * 57.3f, da = want - cop_a;
                    while (da > 180.0f) da -= 360.0f; while (da < -180.0f) da += 360.0f;
                    if (da > 7.0f) da = 7.0f; else if (da < -7.0f) da = -7.0f;
                    cop_a += da;
                    float cs = 0.24f + 0.028f * (float)street_heat(); if (cs > 0.38f) cs = 0.38f;
                    float nx = cop_x + sinf(cop_a / 57.3f) * cs, nz = cop_z + cosf(cop_a / 57.3f) * cs;
                    if (nx < -37.5f) nx = -37.5f; else if (nx > 37.5f) nx = 37.5f;
                    if (nz < -37.5f) nz = -37.5f; else if (nz > 37.5f) nz = 37.5f;
                    if (!blocked(nx, cop_z)) cop_x = nx; else cop_a += 35.0f;    /* a wall turns the squad car */
                    if (!blocked(cop_x, nz)) cop_z = nz; else cop_a -= 35.0f;
                }
            } else if (cop_on) {                                                 /* patrol: drift down the road */
                cop_x += sinf(cop_a / 57.3f) * 0.30f; cop_z += cosf(cop_a / 57.3f) * 0.30f;
                if (cop_x > 37.5f || cop_x < -37.5f || cop_z > 37.5f || cop_z < -37.5f) cop_on = 0;
            }
            if (cop_on && seen && cop_mode == 1 && cop_bust_cd <= 0) {
                int can_bust = in_car ? (talk_npc < 0 && prompt_door < 0 && prompt_exit < 0 && show_msg_t <= 0) : street_can;
                float reach = in_car ? (fabsf(car.speed) < 0.10f ? 3.4f : 2.2f) : 2.7f;
                if (can_bust && qd < reach) {
                    if (street_cop_stop()) {                                    /* BUSTED: $25 a star, heat cleared */
                        cop_bust_cd = 720; cop_on = 0; cop_mode = 0; cop_t = 1800;
                        if (in_car) {                                            /* pulled out of the car */
                            leave_car(&px, &pz);
                            if (station != 0) { station = 0; station_apply(); }
                        }
                        redraw = 1;
                    }
                }
            } else if (cop_on && street_heat() == 1 && cop_bust_cd <= 0 && street_can && qd < 5.5f) {
                life_say(in_car ? "THE MPD IS ON YOUR BUMPER. LOSE THEM." : "THE MPD CAR SLOWED DOWN. KEEP CLEAN.");
                sfx(SFX_BELL); cop_bust_cd = 900;
            }
        }

        /* Walking keeps the camera heading the town was entered with. It used to swing round behind the walker, so
         * every press turned the whole world until the walker was going up the screen again: LEFT and RIGHT then
         * moved him the opposite way on screen, and the pad never matched what you saw. With the heading held still,
         * UP is up the screen, RIGHT is right, and LEFT is left. The car still gets a chase camera. */
        if (in_car) {
            if (road_moved) { camyaw = car.a; road_moved = 0; }        /* a new place: no long swing from the old heading */
            else { float d = car.a - camyaw; while (d > 180) d -= 360; while (d < -180) d += 360; camyaw += d * 0.10f; }
        } else if (road_moved) { camyaw = 180; road_moved = 0; }
        float scy = sinf(camyaw / 57.3f), ccy = cosf(camyaw / 57.3f);
        float dist = in_car ? 9.5f : 7.5f, chgt = in_car ? 5.8f : 4.8f;    /* high and far enough to see a door and its sign ahead */
        float camx = px - scy * dist, camz = pz - ccy * dist;
        while (dist > 2.6f && blocked(camx, camz)) { dist -= 0.5f; camx = px - scy * dist; camz = pz - ccy * dist; }
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        float ox = px, oz = pz;
        gluLookAt(camx * SC, chgt * SC, camz * SC, (px + scy * 4.0f) * SC, 2.2f * SC, (pz + ccy * 4.0f) * SC, 0, 1, 0);
        world_horizon();                                 /* the purple city glow on the horizon */
        world_skyline(camx, camz, camyaw);               /* dark roofs, water towers and lit windows all round */
        /* past eight drinks the world rolls like an old set with a bad aerial: the camera banks, and the
         * phone on the bottom screen swims with it (see wobble_fb). */
        if (drunk_level() == 2) glRotateZ(sinf(frame * 0.13f) * 3.2f + sinf(frame * 0.07f) * 1.6f);
        for (int q = 0; q < 4; q++) {
            float qx0 = QC[q][0] - 20.0f, qx1 = QC[q][0] + 20.0f, qz0 = QC[q][1] - 20.0f, qz1 = QC[q][1] + 20.0f;
            float ddx = camx < qx0 ? qx0 - camx : (camx > qx1 ? camx - qx1 : 0.0f);
            float ddz = camz < qz0 ? qz0 - camz : (camz > qz1 ? camz - qz1 : 0.0f);
            if (ddx * ddx + ddz * ddz > 1600.0f) continue;            /* beyond the 40 m far plane */
            float c0 = (qx0 - camx) * scy + (qz0 - camz) * ccy, c1 = (qx1 - camx) * scy + (qz0 - camz) * ccy;
            float c2 = (qx0 - camx) * scy + (qz1 - camz) * ccy, c3 = (qx1 - camx) * scy + (qz1 - camz) * ccy;
            if (c0 < -12.0f && c1 < -12.0f && c2 < -12.0f && c3 < -12.0f) continue;   /* behind the camera */
            glPushMatrix(); glTranslatef(QC[q][0] * SC, 0, QC[q][1] * SC); dl_draw(dl_ground[q]); glPopMatrix(1);
        }
        for (int i = 0; i < dd->nb; i++) {
            const Bldg *b = &dd->b[i];
            float bx = (b->x0 + b->x1) * 0.5f, bz = (b->z0 + b->z1) * 0.5f;
            if ((bx - px) * (bx - px) + (bz - pz) * (bz - pz) > 1024.0f) continue;
            { float bw = (b->x1 - b->x0) * 0.5f, bd = (b->z1 - b->z0) * 0.5f;
              if (!in_view(bx - camx, bz - camz, scy, ccy, (bw > bd ? bw : bd) + 1.5f)) continue; }
            glPushMatrix(); glTranslatef(bx * SC, 0, bz * SC); dl_draw(dl_bldg[i]); glPopMatrix(1);
        }
        lights_on();
        street_draw_world(px, pz, camx, camz, scy, ccy);
        objective_draw(camx, camz, scy, ccy);
        Pose pp;
        walk_pose_simple(&pp, walk, speed, run);
        { float cdx = car.x - px, cdz = car.z - pz; if (in_car || cdx * cdx + cdz * cdz <= 1600.0f) car_draw(); }
        cop_draw();
        foot_cops_draw();
        traffic_draw(camx, camz, scy, ccy);
        if (!in_car) { wr_lod = 1; draw_wrestler(me, px, pz, pyaw, &pp, 2); wr_lod = 0; street_player_gun_draw(px, pz, pyaw); }
        {
            /* People stay drawn out to 20 m (the old range) in front of the camera. Beyond 7 m they use the
             * lean street body, and the 8 nearest are drawn first, so a crowd cannot push the frame past the
             * DS 3D budget while nobody vanishes at the edge of view. */
            int vis[16], nv = 0; float vd[16];
            for (int i = 0; i < nn; i++) {
                if (!npc_out(N[i].d)) continue;
                float ex = N[i].x - ox, ez = N[i].z - oz;
                if (N[i].lk == me || ex * ex + ez * ez > 400.0f) continue;
                if (!in_view(N[i].x - camx, N[i].z - camz, scy, ccy, 1.2f)) continue;
                vis[nv] = i; vd[nv] = ex * ex + ez * ez; nv++;
            }
            for (int a = 0; a < nv && a < 8; a++) {
                int bi = a;
                for (int b = a + 1; b < nv; b++) if (vd[b] < vd[bi]) bi = b;
                if (bi != a) { int ti = vis[a]; vis[a] = vis[bi]; vis[bi] = ti; float td = vd[a]; vd[a] = vd[bi]; vd[bi] = td; }
                int i = vis[a];
                float ex = N[i].x - ox, ez = N[i].z - oz;
                Pose np;
                if (N[i].down) {                    /* knocked down: low on the ground, arms out, not moving */
                    memset(&np, 0, sizeof np);
                    np.py = -MAT_Y - 0.72f;
                    np.sh[0] = np.sh[1] = 150; np.roll[0] = np.roll[1] = 20; np.el[0] = np.el[1] = 8;
                    np.kn[0] = np.kn[1] = 4; np.head = 12;
                } else if (N[i].speed < 0.002f && N[i].d->act) {
                    /* idle activity poses: the block does something besides stand still */
                    int act = N[i].d->act;
                    if (act == 1) dance_jook(&np, frame * 0.17f + i * 1.9f);
                    else if (act == 4) dance_bounce(&np, frame * 0.17f + i * 1.9f);
                    else if (act == 5) dance_reggaeton(&np, frame * 0.16f + i * 1.9f);
                    else if (act == 6) dance_hooker(&np, frame * 0.10f + i * 1.1f);
                    else {
                        memset(&np, 0, sizeof np);
                        if (act == 2) {                     /* crouched over the dice crate, shaking the dice */
                            float sh = sinf(frame * 0.42f + i) * 9;
                            np.py = -MAT_Y - 0.52f; np.torso = 30; np.head = -18;
                            np.hip[0] = np.hip[1] = 74; np.kn[0] = np.kn[1] = 108;
                            np.sh[0] = 54 + sh; np.sh[1] = 50 - sh; np.roll[0] = np.roll[1] = 34; np.el[0] = np.el[1] = 38;
                        } else {                            /* leaning on the wall, arms folded, watching the block */
                            np.torso = 6 + sinf(frame * 0.05f + i) * 1.5f; np.head = -4 + sinf(frame * 0.04f + i * 2) * 6;
                            np.sh[0] = np.sh[1] = 34; np.el[0] = np.el[1] = 112; np.roll[0] = np.roll[1] = 46;
                            np.hip[0] = 5; np.hip[1] = -5; np.kn[0] = np.kn[1] = 9; np.py = -MAT_Y;
                        }
                    }
                } else walk_pose_simple(&np, N[i].walk, N[i].speed, 0);
                wr_lod = vd[a] > 49.0f ? 2 : 1;
                draw_wrestler(N[i].lk, N[i].x, N[i].z, N[i].yaw, &np, 3 + i); wr_lod = 0;
            }
        }
        robes_draw(camx, camz, scy, ccy);
        world_glow(px, pz, camx, camz, scy, ccy);
        if (rain_now()) draw_rain(px, pz);
        sky_now();
        glFlush(0);
        swiWaitForVBlank();
        if (life_note_t > 0) life_note_t--;
        if (show_msg_t > 0) { show_msg_t--; if (!show_msg_t) redraw = 1; }
        if (redraw || street_rec_on() || (frame & 7) == 0) phone_draw(px, pz, pyaw);
    }
    world_fog(0);
    if (phonk_radio_on()) phonk_radio(0);
    station = 0;
    bgm_stop();
    world_tex_free(-1);
    glClearColor(4, 4, 8, 31);
}

// ---------------------------------------------------------------- title screen and opening cutscene (front.c)
// Every North Memphis boot goes: NOTAREAL mark (main.c), the title screen, a short film of the four districts,
// then the block. The title screen runs a slow camera over the Smokey City crossroads with the title track
// (PH_SONGS[0]) and a cassette spinner on the bottom screen; A, START or a tap starts the film. The film is
// four shots (one per district, each with its own track) with caption cards, and A/START/B/touch skips it.
static void ns_rect(u16 *fb, int x0, int y0, int x1, int y1, int r, int g, int b);
static void ns_disc(u16 *fb, int cx, int cy, int r, int rr, int gg, int bb);

/* the title tape: a real compact cassette, not a box - rounded shell with bevels, cream label with a gold
 * SIDE A band and hand-written title, clear window with two round reels and brown tape packs, hub teeth
 * that turn with the track, the head trapezoid with capstan holes and exposed tape, and corner screws. */
static void north_title_cassette(u16 *fb, int t)
{
    const int x0 = 82, y0 = 99, x1 = 174, y1 = 156, cx = 128, cy = 141;
    /* shadow and rounded shell */
    ns_rect(fb, x0 + 3, y0 + 3, x1 + 3, y1 + 3, 1, 0, 2);
    ns_rect(fb, x0 + 3, y0, x1 - 3, y1, 5, 5, 7);
    ns_rect(fb, x0, y0 + 3, x1, y1 - 3, 5, 5, 7);
    ns_rect(fb, x0 + 3, y0, x1 - 3, y0 + 2, 18, 18, 22);          /* lit top edge */
    ns_rect(fb, x0, y0 + 3, x0 + 2, y1 - 3, 11, 11, 14);          /* lit left edge */
    ns_rect(fb, x1 - 2, y0 + 3, x1, y1 - 3, 2, 2, 3);             /* dark right edge */
    ns_rect(fb, x0 + 3, y1 - 1, x1 - 3, y1, 1, 1, 2);             /* dark bottom edge */
    ns_rect(fb, x0 + 9, y0 + 1, x0 + 14, y0 + 2, 2, 2, 3);        /* write-protect notches */
    ns_rect(fb, x1 - 14, y0 + 1, x1 - 9, y0 + 2, 2, 2, 3);
    /* cream label: gold SIDE A band with the red seam, two hand-written lines */
    ns_rect(fb, x0 + 6, 102, x1 - 6, 131, 30, 27, 22);
    ns_rect(fb, x0 + 6, 102, x1 - 6, 111, 29, 23, 7);
    ns_rect(fb, x0 + 6, 111, x1 - 6, 112, 13, 3, 4);
    ns_rect(fb, x0 + 6, 129, x1 - 6, 131, 15, 13, 11);
    draw_text(fb, font_ui_bin, x0 + 9, 102, "SIDE A", RGB15(5, 3, 2));
    draw_text(fb, font_ui_bin, x1 - 36, 102, "C-90", RGB15(5, 3, 2));
    draw_text_c(fb, font_ui_bin, cx, 112, "NORTH", RGB15(12, 8, 8));
    draw_text_c(fb, font_ui_bin, cx, 120, "MEMPHIS", RGB15(12, 8, 8));
    /* clear window: frame, glass, two tape packs and hubs with turning teeth */
    ns_rect(fb, cx - 35, 132, cx + 35, 151, 13, 13, 16);
    ns_rect(fb, cx - 33, 134, cx + 33, 149, 2, 2, 3);
    ns_rect(fb, cx - 28, 135, cx - 18, 136, 16, 16, 20);          /* glint on the clear plastic */
    ns_rect(fb, cx + 14, 147, cx + 27, 148, 12, 12, 15);
    for (int r = 0; r < 2; r++) {
        int rx = r ? cx + 18 : cx - 18;
        float a = (float)t * (r ? 0.075f : 0.060f);
        ns_disc(fb, rx, cy, 7, 20, 10, 6);                         /* the wound tape pack */
        ns_disc(fb, rx, cy, 5, 27, 15, 9);                         /* brighter inner coil */
        ns_disc(fb, rx, cy, 4, 29, 28, 26);                       /* the hub */
        ns_disc(fb, rx, cy, 2, 4, 4, 6);                          /* the spindle hole */
        for (int k = 0; k < 6; k++) {                             /* six hub teeth, turning */
            float an = a + (float)k * 1.0472f;
            int tx = rx + (int)(cosf(an) * 3.0f), ty = cy + (int)(sinf(an) * 3.0f);
            ns_rect(fb, tx, ty, tx + 1, ty + 1, 10, 10, 12);
        }
    }
    ns_rect(fb, cx - 18, cy + 6, cx + 18, cy + 7, 18, 9, 5);      /* tape running between the reels */
    /* the head trapezoid at the bottom: recessed opening, exposed tape and the two capstan holes */
    for (int y = 151; y < 155; y++) {
        int hw = 14 + (y - 151) * 3;
        ns_rect(fb, cx - hw, y, cx + hw, y + 1, y == 151 ? 17 : 10, y == 151 ? 17 : 10, y == 151 ? 21 : 13);
    }
    for (int y = 152; y < 155; y++) {
        int hw = 8 + (y - 152) * 2;
        ns_rect(fb, cx - hw, y, cx + hw, y + 1, 2, 2, 4);
    }
    ns_rect(fb, cx - 10, 153, cx + 10, 154, 16, 8, 5);            /* the tape itself, exposed at the head */
    for (int s = -1; s <= 1; s += 2) {
        int hx = cx + s * 15;
        ns_rect(fb, hx - 1, 152, hx + 1, 155, 22, 22, 26);
        ns_rect(fb, hx, 153, hx + 1, 154, 2, 2, 4);
    }
    /* the shell screws in the corners */
    const int sx[4] = { x0 + 3, x1 - 6, x0 + 3, x1 - 6 }, sy[4] = { 100, 100, 150, 150 };
    for (int i = 0; i < 4; i++) {
        ns_rect(fb, sx[i], sy[i], sx[i] + 3, sy[i] + 3, 20, 20, 24);
        ns_rect(fb, sx[i] + 1, sy[i] + 1, sx[i] + 2, sy[i] + 2, 6, 6, 8);
    }
}

static void north_title_ui(u16 *fb, int t)
{
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(2 + y / 64, 1 + y / 128, 5 + y / 28));
    fill_rect(fb, 0, 20, 256, 74, RGB15(11, 2, 5));
    fill_rect(fb, 0, 20, 256, 21, RGB15(31, 24, 8));
    fill_rect(fb, 0, 73, 256, 74, RGB15(31, 24, 8));
    draw_text_c(fb, font_big_bin, 128, 24, "MEMPHIS", RGB15(31, 26, 10));
    draw_text_c(fb, font_big_bin, 128, 47, "SIGIL", RGB15(30, 4, 6));
    draw_text_c(fb, font_ui_bin, 128, 78, "NORTH MEMPHIS", RGB15(30, 30, 30));
    draw_text_c(fb, font_ui_bin, 128, 88, "THE TAPES ARE STILL PLAYING", RGB15(21, 17, 12));
    north_title_cassette(fb, t);
    if ((t >> 5) & 1) draw_text_c(fb, font_ui_bin, 128, 160, "PRESS START OR A", RGB15(31, 26, 8));
    draw_text_c(fb, font_ui_bin, 128, 177, "NOTAREAL GAME STUDIO  MS-34E", RGB15(14, 14, 18));
}

/* ---- the opening film: a five-beat crime film on SIGIL TAPE 01 ------------------------------------------
 * The film plays after the NOTAREAL mark and fades to black into the title screen. Every beat is a 3D shot
 * on the top screen with a cassette-label card on the bottom screen:
 *   1 THE COME UP   a pistol at the corner-store register, the drawer opens, the bills fly into the bag
 *   2 THE DRIVE-BY  the Regal rolls down Smokey City and the driver fires out of the window
 *   3 THE PALOMINO  a dancer sways in the private room while the player throws money
 *   4 THE CREW      the black suit and six of his girls walk the block toward the camera
 *   5 NORTH MEMPHIS the pistol comes up at the lens, fires, and the flash fades to the title screen
 * START, A, B or a touch skips the film straight to the title screen after its first two seconds. */
enum { FILM_SHOT = 134, FILM_WHITE = 138, FILM_FADE = 146, FILM_S5_LEN = 186, FILM_SKIP_ARM = 120 };
static const int FILM_LEN[5] = { 260, 260, 310, 280, FILM_S5_LEN };
static const char *const FILM_TITLE[5] = { "THE COME UP", "THE DRIVE-BY", "THE PALOMINO", "THE CREW", "NORTH MEMPHIS" };
static const char *const FILM_SUB[5] = { "CORNER STORE, SMOKEY CITY", "FRAYSER BOULEVARD", "THE PRIVATE ROOM", "THE BLOCK", "MEMPHIS SIGIL" };
static const char *const FILM_LINE1[5] = { "A PISTOL AND AN OPEN REGISTER.", "THE REGAL ROLLS. WINDOWS DOWN.", "SHE DANCES.", "BLACK SUIT. SIX GIRLS.", "CLICK." };
static const char *const FILM_LINE2[5] = { "THE FIRST TAPE IS PAID FOR IN CASH.", "THE STREET ANSWERS BACK.", "HE THROWS THE MONEY.", "THE WHOLE BLOCK.", "" };

int north_film_scene = -1;     /* probe hook: 0..4 while the opening film plays, -1 otherwise */
int north_film_frame = 0;      /* probe hook: local frame inside the scene */

static void ns_rect(u16 *fb, int x0, int y0, int x1, int y1, int r, int g, int b)
{
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > 256) x1 = 256; if (y1 > 192) y1 = 192;
    if (x1 <= x0 || y1 <= y0) return;
    if (r < 0) r = 0; else if (r > 31) r = 31;
    if (g < 0) g = 0; else if (g > 31) g = 31;
    if (b < 0) b = 0; else if (b > 31) b = 31;
    fill_rect(fb, x0, y0, x1, y1, RGB15(r, g, b));
}

/* a filled disc on the bottom screen: the cassette reels and hub holes are round, not square */
static void ns_disc(u16 *fb, int cx, int cy, int r, int rr, int gg, int bb)
{
    for (int dy = -r; dy <= r; dy++) {
        int hw = 0;
        while ((hw + 1) * (hw + 1) + dy * dy <= r * r) hw++;
        ns_rect(fb, cx - hw, cy + dy, cx + hw + 1, cy + dy + 1, rr, gg, bb);
    }
}

/* dim the whole bottom framebuffer by v/31: the film cards fade in and out from black */
static void film_dim_fb(u16 *fb, int v)
{
    if (v >= 31) return;
    if (v <= 0) { for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, 0); return; }
    for (int i = 0; i < 256 * 192; i++) {
        u16 c = fb[i];
        int r = ((c & 31) * v) >> 5, g = (((c >> 5) & 31) * v) >> 5, b = (((c >> 10) & 31) * v) >> 5;
        fb[i] = (u16)(r | (g << 5) | (b << 10) | BIT(15));
    }
}

/* the bottom-screen card: a real cassette label for the beat, with the REC header, the gold SIDE A band,
 * the typed title, the two caption lines and the five-beat pip row */
static void film_card(u16 *fb, int shot, int t)
{
    char b[40];
    (void)t;
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(2 + y / 96, 1 + y / 160, 4 + y / 64));
    ns_rect(fb, 0, 0, 256, 18, 13, 2, 4);
    ns_rect(fb, 0, 17, 256, 18, 29, 23, 7);
    draw_text(fb, font_ui_bin, 19, 5, "REC", RGB15(31, 9, 9));
    snprintf(b, sizeof b, "SIGIL TAPE 01 / 05");
    draw_text(fb, font_ui_bin, 148, 5, b, RGB15(29, 27, 22));
    /* the cassette label */
    ns_rect(fb, 12, 28, 244, 150, 30, 27, 22);
    ns_rect(fb, 12, 28, 244, 41, 29, 23, 7);
    ns_rect(fb, 12, 41, 244, 42, 13, 3, 4);
    ns_rect(fb, 12, 147, 244, 150, 16, 13, 11);
    draw_text(fb, font_ui_bin, 18, 32, "SIDE A", RGB15(5, 3, 2));
    snprintf(b, sizeof b, "TRACK %02d", shot + 1);
    draw_text(fb, font_ui_bin, 204, 32, b, RGB15(5, 3, 2));
    draw_text_fit(fb, font_big_bin, 128, 50, FILM_TITLE[shot], RGB15(19, 2, 4), 224);
    ns_rect(fb, 96, 70, 160, 71, 20, 14, 8);
    draw_text_c(fb, font_ui_bin, 128, 76, FILM_SUB[shot], RGB15(26, 12, 8));
    draw_text_c(fb, font_ui_bin, 128, 100, FILM_LINE1[shot], RGB15(6, 4, 3));
    if (FILM_LINE2[shot][0]) draw_text_c(fb, font_ui_bin, 128, 114, FILM_LINE2[shot], RGB15(20, 3, 4));
    draw_text_c(fb, font_ui_bin, 128, 132, "NORTH MEMPHIS - 1997", RGB15(18, 14, 10));
    /* five pips: one per beat */
    for (int i = 0; i < 5; i++) {
        int px = 104 + i * 10;
        int r = i == shot ? 29 : (i < shot ? 16 : 10), g = i == shot ? 23 : (i < shot ? 11 : 8), bl = i == shot ? 7 : (i < shot ? 6 : 9);
        ns_rect(fb, px, 160, px + 6, 166, r, g, bl);
    }
    draw_text_c(fb, font_ui_bin, 128, 176, "START: SKIP", RGB15(16, 15, 18));
}

/* the card is static apart from the blinking REC dot and the fades, so it is drawn once per beat and
 * copied from RAM each frame (redrawing the whole label every frame cost the film most of its frame time) */
static u16 film_card_cache[256 * 192];
static int film_card_scene = -1;
static void film_card_draw(u16 *fb, int sc, int t)
{
    if (film_card_scene != sc) {
        film_card(fb, sc, t);
        memcpy(film_card_cache, fb, sizeof film_card_cache);
        film_card_scene = sc;
    } else memcpy(fb, film_card_cache, sizeof film_card_cache);
    if ((t >> 4) & 1) ns_rect(fb, 8, 7, 15, 12, 31, 4, 5);
    int len = FILM_LEN[sc], v = 31;
    if (t < 9) v = t * 31 / 9;
    else if (sc < 4 && t > len - 11) v = (len - 1 - t) * 31 / 10;
    if (v < 0) v = 0;
    if (v > 31) v = 31;
    film_dim_fb(fb, v);
}

/* the shared 3D shot: camera at (camx, camy, camz) looking at (tx, ty, tz); the district, its people and the car */
static void north_shot_draw(float camx, float camy, float camz, float tx, float ty, float tz, float px, float pz, int walking, int t)
{
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    gluLookAt(camx * SC, camy * SC, camz * SC, tx * SC, ty * SC, tz * SC, 0, 1, 0);
    for (int q = 0; q < 4; q++) { glPushMatrix(); glTranslatef(QC[q][0] * SC, 0, QC[q][1] * SC); dl_draw(dl_ground[q]); glPopMatrix(1); }
    for (int i = 0; i < dd->nb; i++) {
        const Bldg *b = &dd->b[i];
        float bx = (b->x0 + b->x1) * 0.5f, bz = (b->z0 + b->z1) * 0.5f;
        float dx = bx - camx, dz = bz - camz;
        if (dx * dx + dz * dz > 1900.0f) continue;
        glPushMatrix(); glTranslatef(bx * SC, 0, bz * SC); dl_draw(dl_bldg[i]); glPopMatrix(1);
    }
    lights_on();
    { const Look *me = player_look(); Pose pp; walk_pose_simple(&pp, walking ? t * 0.2f : 0.0f, walking ? 0.05f : 0.0f, 0);
      wr_lod = 1; draw_wrestler(me, px, pz, 180, &pp, 2); }
    for (int i = 0; i < nn; i++) {
        if (!npc_out(N[i].d)) continue;
        float ex = N[i].x - camx, ez = N[i].z - camz;
        if (ex * ex + ez * ez > 576.0f) continue;
        Pose np; walk_pose_simple(&np, N[i].walk, N[i].speed, 0);
        wr_lod = 2; draw_wrestler(N[i].lk, N[i].x, N[i].z, N[i].yaw, &np, 3 + (i & 7));
    }
    wr_lod = 0;
    car_draw();
    sky_now();
    glFlush(0);
}

/* ---- the opening film: looks, actors, the pistol, the bills and the fireball ----------------------------- */
static Look film_street, film_suit, film_clerk, film_dancer_src, film_dancer, film_girls[6], film_rival[2];
static int film_looks_ready;
/* The film's own looks (13 bodies, ~41,800 words) live in this pool, not in the shared display-list pool:
 * the shared pool then starts the game with that room free for the town, the rooms and the dancers. */
static u32 film_pool[44000];

/* When the film ends its display lists are simply left in film_pool and its face textures are deleted,
 * so the texture and palette VRAM is back for the game. The film plays once. */
static void film_looks_free(void)
{
    Look *const lk[12] = { &film_street, &film_suit, &film_clerk, &film_dancer_src,
                           &film_girls[0], &film_girls[1], &film_girls[2], &film_girls[3], &film_girls[4], &film_girls[5],
                           &film_rival[0], &film_rival[1] };
    for (int i = 0; i < 12; i++) if (lk[i]->faceTex) glDeleteTextures(1, &lk[i]->faceTex);
    memset(&film_street, 0, sizeof film_street); memset(&film_suit, 0, sizeof film_suit); memset(&film_clerk, 0, sizeof film_clerk);
    memset(&film_dancer_src, 0, sizeof film_dancer_src); memset(&film_dancer, 0, sizeof film_dancer);
    memset(film_girls, 0, sizeof film_girls); memset(film_rival, 0, sizeof film_rival);
    film_looks_ready = 0;
}

static void film_looks_init(void)
{
    if (film_looks_ready) return;
    film_looks_ready = 1;
    npc_look(&film_street, 0, 6, HAIR_SHORT, 0, 1, 0, 4, 1, 5, 1.00f, 1.00f);       /* black tee, jeans, white shoes */
    npc_look(&film_suit,   0, 6, HAIR_SHORT, 0, 1, 0, 4, 4, 4, 1.02f, 1.00f);       /* the pimp suit: sharp black on black */
    npc_look(&film_clerk,  0, 3, HAIR_SHORT, 1, 1, 2, 5, 4, 4, 1.00f, 1.02f);       /* white shirt, black trousers */
    npc_look(&film_dancer_src, 1, 5, HAIR_LONG, 0, 1, 0, 7, 4, 4, 0.96f, 0.90f);    /* the Palomino dancer */
    build_club_look(&film_dancer, &film_dancer_src, 0);                              /* bikini; never topless in the film */
    npc_look(&film_girls[0], 1, 5, HAIR_LONG, 0, 1, 0, 0, 4, 7, 0.95f, 0.90f);       /* red top */
    npc_look(&film_girls[1], 1, 4, HAIR_PONY, 3, 1, 0, 7, 4, 4, 0.94f, 0.88f);       /* purple top, auburn hair */
    npc_look(&film_girls[2], 1, 6, HAIR_CURLY, 0, 1, 0, 6, 4, 6, 0.97f, 0.94f);      /* gold top */
    npc_look(&film_girls[3], 1, 5, HAIR_LONG, 4, 1, 0, 5, 4, 5, 0.93f, 0.86f);       /* white top, blonde hair */
    npc_look(&film_girls[4], 1, 7, HAIR_BUN, 0, 1, 0, 8, 4, 4, 0.96f, 0.92f);        /* orange top */
    npc_look(&film_girls[5], 1, 6, HAIR_PONY, 2, 1, 0, 7, 4, 4, 0.95f, 0.90f);       /* purple, brown hair */
    npc_look(&film_rival[0], 0, 7, HAIR_BALD, 0, 1, 2, 3, 4, 4, 1.00f, 1.05f);
    npc_look(&film_rival[1], 0, 6, HAIR_MULLET, 0, 1, 1, 0, 1, 4, 0.98f, 1.00f);
}

static void film_actor(const Look *lk, float x, float z, float yaw, const Pose *p, int id)
{
    wr_lod = 1;
    draw_wrestler(lk, x, z, yaw, p, id);
    wr_lod = 0;
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
}

static void film_shadow(float x, float z, float r, int ry, int rg, int rb)
{
    box(x - r, 0.004f, z - r * 0.75f, x + r, 0.007f, z + r * 0.75f, ry, rg, rb);
}

/* the pistol, metres: origin at the grip, +z is the barrel. A boxy .38 with a bright slide, wooden grip
 * and a little muzzle flare when fl is set. */
static void film_gun(float x, float y, float z, float yaw, float s, int fl)
{
    glPushMatrix();
    glTranslatef(x * SC, y * SC, z * SC);
    glRotateY(yaw);
    glScalef(s, s, s);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
    box(-0.038f, 0.025f, 0.06f, 0.038f, 0.105f, 0.56f, 182, 188, 208);       /* slide */
    box(-0.042f, -0.035f, 0.04f, 0.042f, 0.055f, 0.31f, 78, 82, 98);         /* frame */
    box(-0.038f, -0.20f, -0.05f, 0.038f, 0.02f, 0.10f, 96, 62, 38);          /* wooden grip */
    box(-0.014f, 0.105f, -0.03f, 0.014f, 0.135f, 0.04f, 60, 62, 72);         /* hammer */
    box(-0.012f, 0.105f, 0.46f, 0.012f, 0.130f, 0.54f, 70, 72, 84);          /* front sight */
    box(-0.023f, 0.048f, 0.561f, 0.023f, 0.084f, 0.574f, 8, 8, 12);          /* the muzzle bore */
    box(-0.031f, 0.040f, 0.560f, 0.031f, 0.046f, 0.572f, 54, 56, 70);
    if (fl) box(-0.085f, 0.02f, 0.56f, 0.085f, 0.19f, 0.74f, 255, 214, 110);
    glPopMatrix(1);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
}

/* a green bill: two faces and a dark seal, drawn in its own little rotation */
static void film_bill(float x, float y, float z, float yaw, float tilt)
{
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
    glPushMatrix();
    glTranslatef(x * SC, y * SC, z * SC);
    glRotateY(yaw); glRotateX(tilt);
    box(-0.085f, -0.006f, -0.045f, 0.085f, 0.006f, 0.045f, 66, 196, 92);
    box(-0.060f, 0.006f, -0.028f, 0.060f, 0.009f, 0.028f, 150, 232, 150);
    box(-0.018f, 0.009f, -0.045f, 0.018f, 0.012f, -0.020f, 30, 110, 56);
    glPopMatrix(1);
}

/* a blast out of a barrel pointing +x (the drive-by): s = size in metres */
static void film_blast_x(float x, float y, float z, float s)
{
    box(x - 0.10f * s, y - 0.10f * s, z - 0.10f * s, x + 0.16f * s, y + 0.10f * s, z + 0.10f * s, 255, 228, 130);
    box(x + 0.10f * s, y - 0.05f * s, z - 0.05f * s, x + 0.55f * s, y + 0.05f * s, z + 0.05f * s, 255, 176, 52);
    box(x + 0.55f * s, y - 0.03f * s, z - 0.03f * s, x + 0.95f * s, y + 0.03f * s, z + 0.03f * s, 255, 244, 190);
    box(x - 0.04f * s, y + 0.10f * s, z - 0.03f * s, x + 0.28f * s, y + 0.26f * s, z + 0.03f * s, 255, 150, 40);
    box(x - 0.04f * s, y - 0.26f * s, z - 0.03f * s, x + 0.28f * s, y - 0.10f * s, z + 0.03f * s, 255, 150, 40);
}

/* the pistol blast at the lens (scene 5): a growing star out of the muzzle, along the barrel yaw */
static void film_blast_cam(float x, float y, float z, float yaw, float s)
{
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(30));
    glPushMatrix();
    glTranslatef(x * SC, y * SC, z * SC);
    glRotateY(yaw);
    glScalef(s, s, s);
    box(-0.22f, -0.22f, -0.05f, 0.22f, 0.22f, 0.35f, 255, 150, 40);
    box(-0.14f, -0.14f, 0.10f, 0.14f, 0.14f, 0.50f, 255, 220, 100);
    box(-0.075f, -0.075f, 0.25f, 0.075f, 0.075f, 0.65f, 255, 252, 230);
    for (int i = 0; i < 8; i++) {
        float a = (float)i * 0.7854f;
        float len = (i & 1) ? 0.85f : 0.60f, th = 0.07f + 0.03f * (i & 1);
        glPushMatrix();
        glTranslatef(0, 0, 0.22f * SC);
        glRotateZ(a * 57.2958f);
        box(-len, -th, -0.02f, len, th, 0.06f, (i & 1) ? 255 : 250, (i & 1) ? 236 : 204, (i & 1) ? 170 : 110);
        glPopMatrix(1);
    }
    glPopMatrix(1);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
}

static void film_pose_cower(Pose *p)
{
    memset(p, 0, sizeof *p);
    p->py = -MAT_Y - 0.34f; p->torso = 28; p->head = -16;
    p->sh[0] = p->sh[1] = 156; p->roll[0] = p->roll[1] = 28; p->el[0] = p->el[1] = 122;
    p->kn[0] = p->kn[1] = 62; p->hip[0] = p->hip[1] = 40;
}
static void film_pose_flat(Pose *p)
{
    memset(p, 0, sizeof *p);
    p->body = -90; p->py = -MAT_Y + 0.10f; p->head = 10;
    p->sh[0] = 20; p->sh[1] = 38; p->roll[0] = 58; p->roll[1] = 46;
    p->kn[0] = 10; p->kn[1] = 22;
}

/* ---- beat 1: the armed robbery --------------------------------------------------------------------------- */
static void film_scene1(int t, int len)
{
    static const int PC[8][3] = { {210,60,50},{230,190,60},{70,130,200},{230,230,220},{90,170,90},{220,110,40},{160,90,180},{220,120,150} };
    float u = (float)t / (float)(len - 1);
    float px = -0.55f, pz = 0.72f;
    float camx = 0.80f - 0.50f * u, camy = 1.50f - 0.05f * u, camz = 3.50f - 0.70f * u;
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
    glClearColor(3, 1, 3, 31);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    gluLookAt(camx * SC, camy * SC, camz * SC, (0.10f - 0.20f * u) * SC, 1.12f * SC, -0.85f * SC, 0, 1, 0);
    /* the checker floor */
    for (int iz = 0; iz < 11; iz++)
        for (int ix = 0; ix < 11; ix++) {
            int l = (ix + iz) & 1;
            float x0 = -3.0f + ix * 0.58f, z0 = -2.4f + iz * 0.50f;
            box(x0, -0.02f, z0, x0 + 0.58f, 0.0f, z0 + 0.50f, l ? 64 : 40, l ? 50 : 32, l ? 48 : 36);
        }
    /* the store shell */
    box(-3.5f, 0, -3.55f, 3.5f, 2.95f, -3.35f, 48, 34, 28);
    box(-3.5f, 0, -3.35f, 3.5f, 0.95f, -3.33f, 38, 26, 22);
    box(-3.65f, 0, -3.60f, -3.45f, 2.95f, 2.6f, 34, 24, 22);
    box(3.45f, 0, -3.60f, 3.65f, 2.95f, 2.6f, 40, 28, 24);
    /* shelves and goods */
    for (int r = 0; r < 4; r++) {
        float sy = 1.02f + r * 0.44f;
        box(-3.15f, sy - 0.04f, -3.22f, 3.15f, sy, -2.88f, 70, 50, 32);
        for (int i = 0; i < 16; i++) {
            if (((i * 7 + r * 3) % 11) == 0) continue;
            int c = (i * 3 + r * 5) % 8;
            float x0 = -3.05f + i * 0.385f, h = 0.22f + ((i + r) % 3) * 0.05f;
            box(x0, sy, -3.15f, x0 + 0.24f, sy + h, -2.93f, PC[c][0], PC[c][1], PC[c][2]);
        }
    }
    /* two neon strips over the shelves */
    box(-2.5f, 2.76f, -3.34f, -0.9f, 2.84f, -3.30f, 255, 76, 168);
    box(-2.58f, 2.71f, -3.34f, -0.82f, 2.74f, -3.30f, 120, 34, 86);
    box(0.7f, 2.76f, -3.34f, 2.3f, 2.84f, -3.30f, 70, 226, 255);
    box(0.62f, 2.71f, -3.34f, 2.38f, 2.74f, -3.30f, 30, 110, 130);
    /* the counter, panels, register and the bag */
    box(-1.9f, 0, -1.48f, 1.95f, 0.97f, -0.74f, 74, 48, 30);
    box(-1.98f, 0.97f, -1.56f, 2.03f, 1.04f, -0.66f, 108, 78, 48);
    for (int i = 0; i < 6; i++) { float x0 = -1.8f + i * 0.62f; box(x0, 0.08f, -0.73f, x0 + 0.50f, 0.90f, -0.71f, 58, 36, 22); }
    box(0.72f, 1.04f, -1.25f, 1.16f, 1.36f, -0.93f, 58, 60, 68);
    box(0.74f, 1.36f, -1.23f, 1.14f, 1.41f, -0.95f, 80, 82, 92);
    for (int i = 0; i < 4; i++) box(0.77f + i * 0.09f, 1.41f, -1.17f, 0.83f + i * 0.09f, 1.44f, -1.09f, 200, 196, 170);
    box(0.78f, 1.20f, -0.94f, 1.10f, 1.30f, -0.92f, 18, 28, 20);
    box(0.82f, 1.24f, -0.92f, 1.06f, 1.27f, -0.91f, 90, 240, 120);
    { float dr = t < 60 ? 0.0f : (t < 86 ? (t - 60) / 26.0f : 1.0f);
      box(0.74f, 1.06f, -0.92f + dr * 0.30f, 1.14f, 1.16f, -0.70f + dr * 0.30f, 78, 80, 88);
      if (dr > 0.55f) box(0.78f, 1.16f, -0.86f + dr * 0.30f, 1.10f, 1.20f, -0.76f + dr * 0.30f, 66, 200, 100); }
    box(-1.30f, 1.04f, -1.35f, -0.62f, 1.24f, -0.70f, 26, 26, 32);
    box(-1.24f, 1.24f, -1.30f, -0.68f, 1.27f, -0.74f, 40, 40, 48);
    box(-1.12f, 1.27f, -1.06f, -0.80f, 1.30f, -0.98f, 18, 18, 22);
    /* the ceiling tubes */
    box(-1.7f, 2.82f, -1.30f, 1.7f, 2.90f, -1.10f, 236, 232, 208);
    box(-1.7f, 2.82f, -2.70f, 1.7f, 2.90f, -2.50f, 212, 208, 190);
    /* the money flying from the drawer into the bag */
    for (int i = 0; i < 13; i++) {
        float bu = (float)(t - (96 + i * 10)) / 44.0f;
        if (bu < 0.0f || bu > 1.0f) continue;
        float a = 1.0f - bu;
        float bx = a * a * 0.90f + 2 * a * bu * 0.05f + bu * bu * (-0.86f);
        float by = a * a * 1.30f + 2 * a * bu * 2.10f + bu * bu * 1.16f;
        float bz = a * a * (-0.80f) + 2 * a * bu * (-0.15f) + bu * bu * (-0.95f);
        film_bill(bx, by, bz, (float)((i * 47 + t * 6) % 360), 30 + 25 * sinf(t * 0.2f + i));
    }
    /* the player, back to the camera, pistol on the clerk */
    {
        Pose pp; memset(&pp, 0, sizeof pp); pp.py = -MAT_Y;
        float sw = sinf(t * 0.15f);
        pp.torso = 4 + 1.4f * sinf(t * 0.07f); pp.head = -4;
        pp.sh[0] = 36; pp.roll[0] = 20; pp.el[0] = 92 + 6 * sw;
        pp.sh[1] = 84 + 1.6f * sw; pp.roll[1] = 8; pp.el[1] = 8;
        pp.hip[0] = 8; pp.hip[1] = -5; pp.kn[0] = 12; pp.kn[1] = 10; pp.hroll[0] = pp.hroll[1] = 5;
        film_shadow(px, pz, 0.42f, 12, 6, 10);
        film_actor(&film_street, px, pz, 180.0f, &pp, 2);
        film_gun(px + 0.25f, 1.40f, pz - 0.56f, 180.0f, 1.35f, 0);
    }
    /* the clerk with his hands up behind the counter */
    {
        Pose cp; memset(&cp, 0, sizeof cp); cp.py = -MAT_Y;
        float tr = sinf(t * 0.31f) * 3.0f + sinf(t * 0.17f + 1.0f) * 2.0f;
        cp.torso = -6 - 2 * fabsf(sinf(t * 0.05f)); cp.head = -8;
        cp.sh[0] = 160 + tr; cp.sh[1] = 158 - tr; cp.roll[0] = cp.roll[1] = 20; cp.el[0] = cp.el[1] = 18;
        cp.hip[0] = 4; cp.hip[1] = -4; cp.kn[0] = 6; cp.kn[1] = 6;
        film_actor(&film_clerk, 0.55f, -1.95f, 0.0f, &cp, 3);
    }
    lights_on();
    glFlush(0);
    if (t == 0) sfx(SFX_SLAM);
    if (t == 60) sfx(SFX_COIN);
}

/* ---- beat 2: the drive-by -------------------------------------------------------------------------------- */
static void film_scene2(int t, int len)
{
    static const float RIVX[2] = { 3.15f, 4.0f }, RIVZ[2] = { 5.6f, 5.2f };
    static const int SHOT_AT[4] = { 104, 142, 180, 214 };
    float u = (float)t / (float)(len - 1);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
    float cx = 3.4f * u;
    float carx = -6.5f + t * 0.062f;
    car.x = carx; car.z = -1.4f; car.a = 90.0f; car.speed = 0.05f; car_col = 0; car_kind = 0; body_roll = 0; crash_t = 0;
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    gluLookAt(cx * SC, 1.43f * SC, 9.0f * SC, (cx + 0.9f) * SC, 1.08f * SC, -0.6f * SC, 0, 1, 0);
    for (int q = 0; q < 4; q++) { glPushMatrix(); glTranslatef(QC[q][0] * SC, 0, QC[q][1] * SC); dl_draw(dl_ground[q]); glPopMatrix(1); }
    for (int i = 0; i < dd->nb; i++) {
        const Bldg *b = &dd->b[i];
        float bx = (b->x0 + b->x1) * 0.5f, bz = (b->z0 + b->z1) * 0.5f;
        float dx = bx - cx, dz = bz - 1.0f;
        if (dx * dx + dz * dz > 2000.0f) continue;
        glPushMatrix(); glTranslatef(bx * SC, 0, bz * SC); dl_draw(dl_bldg[i]); glPopMatrix(1);
    }
    lights_on();
    /* the two on the corner */
    for (int i = 0; i < 2; i++) {
        Pose rp;
        int cower_at = i == 0 ? 138 : 164;
        int flat_at = 200 + i * 8;
        if (t < cower_at) { walk_pose_simple(&rp, 0.4f + i * 1.3f, 0.0f, 0); rp.head = -6 - 7 * sinf(t * 0.10f + i * 2.0f); }
        else if (t < flat_at) film_pose_cower(&rp);
        else film_pose_flat(&rp);
        film_actor(&film_rival[i], RIVX[i], RIVZ[i], 215.0f + i * 10.0f, &rp, 5 + i);
    }
    /* a trash can on the corner and the sparks where the rounds land */
    box(4.4f, 0, 6.2f, 5.1f, 0.95f, 6.8f, 38, 52, 42);
    box(4.34f, 0.95f, 6.14f, 5.16f, 1.04f, 6.86f, 28, 38, 34);
    for (int i = 0; i < 4; i++) {
        int d = t - SHOT_AT[i];
        if (d >= 0 && d < 4) {
            float sx = 5.5f + i * 0.4f, sy = 0.9f + (i & 1) * 0.35f;
            box(sx - 0.07f, sy - 0.07f, 5.95f, sx + 0.07f, sy + 0.07f, 6.10f, 255, 232, 150);
        }
    }
    /* the Regal, the arm and the pistol out of the driver window */
    car_draw();
    {
        int fl = -1;
        for (int i = 0; i < 4; i++) { int d = t - SHOT_AT[i]; if (d >= 0 && d < 11) fl = d; }
        if (carx > -4.0f && carx < 8.2f) {
            box(carx - 0.05f, 1.19f, -0.60f, carx + 0.28f, 1.40f, -0.42f, 24, 24, 30);      /* sleeve */
            box(carx + 0.26f, 1.25f, -0.58f, carx + 0.58f, 1.37f, -0.44f, 140, 96, 66);      /* forearm */
            film_gun(carx + 0.58f, 1.33f, -0.51f, 90.0f, 1.35f, fl >= 0);
            if (fl >= 0) film_blast_x(carx + 0.58f + 0.82f, 1.39f, -0.51f, 1.0f + 0.22f * fl);
        }
    }
    sky_now();
    glFlush(0);
    if (t == 0) sfx(SFX_SLAM);
    for (int i = 0; i < 4; i++) if (t == SHOT_AT[i]) sfx(SFX_GUN);
}

/* ---- beat 3: the Palomino private room --------------------------------------------------------------- */
static void film_scene3(int t, int len)
{
    float px = 0.18f, pz = -0.42f;
    float dxp = -0.38f, dzp = 0.22f;
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
    glClearColor(3, 0, 2, 31);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    float cz = 2.72f - 0.28f * ((float)t / (float)(len - 1));
    gluLookAt(0.22f * SC, 1.32f * SC, cz * SC, -0.05f * SC, 1.02f * SC, -0.25f * SC, 0, 1, 0);
    /* the room */
    box(-3.5f, -0.05f, -3.0f, 3.5f, 0.0f, 2.2f, 44, 12, 22);
    box(-3.5f, 0, -3.25f, 3.5f, 3.0f, -3.0f, 54, 12, 26);
    for (int i = 0; i < 10; i++) {
        float x0 = -3.35f + i * 0.68f;
        box(x0, 0.12f, -2.97f, x0 + 0.48f, 2.62f, -2.84f, 96, 18, 42);
        box(x0, 0.12f, -2.84f, x0 + 0.10f, 2.62f, -2.80f, 122, 26, 54);
    }
    box(-3.5f, 0, -2.84f, 3.5f, 0.10f, -1.90f, 68, 22, 40);
    box(-2.34f, 0.10f, -2.68f, -2.22f, 3.0f, -2.56f, 198, 170, 96);
    box(-2.46f, 0.10f, -2.80f, -2.10f, 0.20f, -2.44f, 140, 118, 66);
    /* chair */
    box(-0.24f, 0.0f, -1.02f, 0.64f, 1.22f, -0.86f, 70, 18, 34);
    box(-0.28f, 1.22f, -1.06f, 0.68f, 1.30f, -0.82f, 150, 114, 58);
    box(-0.16f, 0.28f, -0.88f, 0.56f, 0.44f, -0.18f, 96, 28, 46);
    box(-0.32f, 0.30f, -0.90f, -0.20f, 0.62f, -0.20f, 82, 22, 38);
    box(0.60f, 0.30f, -0.90f, 0.72f, 0.62f, -0.20f, 82, 22, 38);
    box(-1.15f, 0.006f, -0.80f, 1.20f, 0.018f, 0.95f, 104, 36, 58);
    /* the dancer */
    {
        Pose dp; memset(&dp, 0, sizeof dp);
        float a = t * 0.085f, s = sinf(a), c = cosf(a), s2 = sinf(a * 1.7f);
        dp.py = -MAT_Y - 0.025f - 0.03f * fabsf(s);
        dp.torso = 5 + 7 * s; dp.head = -7 - 4 * s;
        dp.twist = 15 * s; dp.hipy = 18 * s2; dp.bank = 7 * c;
        dp.sh[0] = 148 + 16 * s; dp.sh[1] = 138 - 16 * s; dp.roll[0] = dp.roll[1] = 22;
        dp.el[0] = 62 + 16 * s2; dp.el[1] = 70 - 16 * s2;
        dp.hip[0] = 9 + 14 * s; dp.hip[1] = 9 - 14 * s; dp.kn[0] = 18 + 9 * fabsf(s); dp.kn[1] = 18 + 9 * fabsf(c);
        dp.hroll[0] = dp.hroll[1] = 8;
        film_shadow(dxp, dzp, 0.36f, 24, 4, 10);
        film_actor(&film_dancer, dxp, dzp, 139.0f, &dp, 4);
    }
    /* the player in the chair, throwing money */
    {
        Pose pp; memset(&pp, 0, sizeof pp);
        float toss = fmodf((float)t, 46.0f) / 46.0f;
        float arm_k = toss < 0.45f ? sinf(toss / 0.45f * 1.5708f) : cosf((toss - 0.45f) / 0.55f * 1.5708f);
        if (arm_k < 0) arm_k = 0;
        pp.py = -MAT_Y - 0.40f;
        pp.torso = 5 + 1.5f * sinf(t * 0.06f); pp.head = -4 + 2 * sinf(t * 0.05f);
        pp.hip[0] = pp.hip[1] = 80; pp.kn[0] = pp.kn[1] = 76; pp.hroll[0] = pp.hroll[1] = 6;
        pp.sh[0] = 34; pp.roll[0] = 16; pp.el[0] = 56;
        pp.sh[1] = 38 + 54 * arm_k; pp.roll[1] = 22 - 14 * arm_k; pp.el[1] = 66 - 54 * arm_k;
        film_actor(&film_street, px, pz, 8.0f, &pp, 2);
    }
    /* the money: new bills every ten frames, then lying on the floor */
    for (int i = 0; i < 30; i++) {
        int st = 20 + i * 10;
        float bu = (float)(t - st) / 64.0f;
        if (bu >= 0.0f && bu <= 1.0f) {
            float sx = px - 0.34f, sy = 1.32f, sz = pz + 0.02f;
            float ex = dxp + 0.28f * sinf(i * 2.1f), ez = dzp + 0.30f * cosf(i * 1.7f);
            float x = sx + (ex - sx) * bu + 0.12f * sinf(bu * 6.2832f + i);
            float z = sz + (ez - sz) * bu;
            float y = sy + 2.0f * bu * (1.0f - bu) * 1.6f + 0.12f * sinf(i * 1.3f) * bu - 1.28f * bu * bu;
            if (y < 0.05f) y = 0.05f + 0.10f * fabsf(sinf(t * 0.2f + i));
            film_bill(x, y, z, (float)((i * 53 + t * 5) % 360), 30 + 40 * sinf(t * 0.16f + i));
        } else if (bu > 1.0f) {
            float ex = dxp + 0.45f * sinf(i * 2.1f), ez = dzp + 0.50f * cosf(i * 1.7f);
            if (((i * 5) % 7) < 4) film_bill(ex, 0.03f + (i % 3) * 0.012f, ez, i * 37.0f, 0.0f);
        }
    }
    lights_on();
    glFlush(0);
    if (t == 0) sfx(SFX_SLAM);
    if (t == 20) sfx(SFX_COIN);
}

/* ---- beat 4: the black suit and the crew on the block ------------------------------------------------ */
static void film_scene4(int t, int len)
{
    float gz = -2.2f + t * 0.030f;                  /* the crew walks toward the camera */
    float cz = 6.4f + t * 0.019f;                   /* the camera backs away, slower */
    float cx = 0.35f * sinf(t * 0.011f);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
    static const float GX[6] = { -1.95f, -1.24f, -0.62f, 0.66f, 1.30f, 1.98f };
    static const float GZ[6] = { 0.30f, -0.28f, 0.22f, -0.30f, 0.24f, 0.34f };
    (void)len;
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    gluLookAt(cx * SC, 1.36f * SC, cz * SC, 0.0f * SC, 1.15f * SC, (gz - 0.15f) * SC, 0, 1, 0);
    for (int q = 0; q < 4; q++) { glPushMatrix(); glTranslatef(QC[q][0] * SC, 0, QC[q][1] * SC); dl_draw(dl_ground[q]); glPopMatrix(1); }
    for (int i = 0; i < dd->nb; i++) {
        const Bldg *b = &dd->b[i];
        float bx = (b->x0 + b->x1) * 0.5f, bz = (b->z0 + b->z1) * 0.5f;
        float dx = bx - 0.0f, dz = bz - 2.0f;
        if (dx * dx + dz * dz > 2300.0f) continue;
        glPushMatrix(); glTranslatef(bx * SC, 0, bz * SC); dl_draw(dl_bldg[i]); glPopMatrix(1);
    }
    lights_on();
    for (int i = 0; i < 6; i++) {
        float ph = t * 0.15f + i * 1.31f;
        Pose gp; walk_pose_simple(&gp, ph, 0.05f, 0);
        gp.bank += 3.5f * sinf(ph); gp.hipy = 9.0f * sinf(ph + 0.8f);
        film_shadow(GX[i], gz + GZ[i], 0.34f, 14, 5, 9);
        film_actor(&film_girls[i], GX[i] + 0.05f * sinf(ph * 0.5f + i), gz + GZ[i], 0.0f, &gp, 4 + i);
    }
    {
        float ph = t * 0.148f;
        Pose pp; walk_pose_simple(&pp, ph, 0.05f, 0);
        pp.torso += 2.0f; pp.bank += 4.0f * sinf(ph);
        film_shadow(0.0f, gz, 0.40f, 12, 6, 10);
        film_actor(&film_suit, 0.0f, gz, 0.0f, &pp, 2);
    }
    sky_now();
    glFlush(0);
    if (t == 0) sfx(SFX_SLAM);
    if (t == 24) sfx(SFX_STEP);
    if (t == 120) sfx(SFX_STEP);
    if (t == 216) sfx(SFX_STEP);
}

/* ---- beat 5: the pistol at the lens, the shot, the flash and the fade to the title -------------------- */
static void film_scene5(int t, int len)
{
    (void)len;
    if (t >= FILM_WHITE) {                             /* the flash holds white, then fades to black */
        int v = 31;
        if (t >= FILM_FADE) { v = 31 - (t - FILM_FADE) * 31 / 20; if (v < 0) v = 0; }
        glClearColor(v, v, v, 31);
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        glFlush(0);
        return;
    }
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
    glClearColor(3, 1, 5, 31);
    float k = t < 44 ? (float)t / 44.0f : 1.0f;
    k = k * k * (3.0f - 2.0f * k);
    float shake = t >= FILM_SHOT ? (FILM_SHOT + 4 - t) * 0.018f : 0.0f;
    float u = (float)t / (float)FILM_SHOT; if (u > 1.0f) u = 1.0f;
    float camz = 2.38f - 0.40f * u + shake;
    float camx = 0.80f - 0.22f * u + 0.04f * sinf(t * 0.045f);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    gluLookAt(camx * SC, (1.47f + 0.01f * sinf(t * 0.11f)) * SC, camz * SC, -0.02f * SC, 1.36f * SC, 0.42f * SC, 0, 1, 0);
    /* the club shell behind him */
    box(-3.0f, 0, -3.6f, 3.0f, 3.0f, -3.3f, 40, 10, 20);
    box(-3.0f, 0, -3.3f, 3.0f, 0.05f, 1.8f, 48, 14, 24);
    for (int i = 0; i < 8; i++) {
        float x0 = -2.9f + i * 0.75f;
        box(x0, 0.1f, -3.26f, x0 + 0.50f, 2.7f, -3.12f, 92, 18, 40);
        box(x0, 0.1f, -3.12f, x0 + 0.09f, 2.7f, -3.08f, 118, 24, 50);
    }
    box(-1.4f, 0.6f, -3.05f, -0.2f, 2.2f, -2.95f, 60, 14, 30);
    /* the player in the black suit, the left arm coming up with the pistol (camera on his left side) */
    Pose pp; memset(&pp, 0, sizeof pp); pp.py = -MAT_Y;
    float sw = sinf(t * 0.22f);
    pp.torso = -2 + 1.2f * sinf(t * 0.08f); pp.head = 2;
    pp.sh[1] = 12; pp.roll[1] = 14; pp.el[1] = 16;
    pp.sh[0] = 15 + 42 * k + 0.8f * sw; pp.roll[0] = 12 + 4 * k; pp.el[0] = 80 - 48 * k;
    pp.hip[0] = 8; pp.hip[1] = -6; pp.kn[0] = 10; pp.kn[1] = 12; pp.hroll[0] = pp.hroll[1] = 5;
    film_actor(&film_suit, 0.0f, 0.0f, 0.0f, &pp, 2);
    /* the pistol in the left hand, held out to his left and turned on the lens */
    {
        float gs = 1.22f;
        float gx = 0.27f, gy = 1.54f, gz = 0.62f;
        float gyaw = atan2f(camx - gx, camz - gz) * 57.2958f - 16.0f;
        film_gun(gx, gy, gz, gyaw, gs, t >= FILM_SHOT);
        if (t >= FILM_SHOT) {
            float bs = 1.0f + 0.62f * (t - FILM_SHOT);
            float bz = 0.58f * gs;
            film_blast_cam(gx + sinf(gyaw / 57.2958f) * bz, gy + 0.065f, gz + cosf(gyaw / 57.2958f) * bz, gyaw, bs);
        }
    }
    lights_on();
    glFlush(0);
    if (t == 70) sfx(SFX_UI);
    if (t == FILM_SHOT) { sfx(SFX_GUN); sfx(SFX_SLAM); bgm_stop(); }
}

void north_film_play(u16 *subfb)
{
    int skipped = 0;
    /* The film looks are recorded into film_pool, not the shared pool, so the ~41,800 words of the film
     * never reduce the room the town, the rooms and the dancers need for the rest of the session. */
    rec_pool(film_pool, REC_WORDS(film_pool));
    film_looks_init();
    rec_pool(NULL, 0);
    who_player = C_JOE;
    cur = 0; dd = &DIST[0];
    clock_min = 22 * 60;
    north_sky_on = 0;
    bgm_start(3);                     /* RALEIGH: the driving track for the film (never the title track) */
    /* A key press or a pen still down from the boot load (the NOTAREAL mark or the LOADING card) must not
     * skip the film. Consume one input reading here, and ignore all skip input for the first FILM_SKIP_ARM
     * frames of scene 0, so a player tapping through the load screen still gets the whole film; a fresh
     * press or tap after that skips to the title. */
    input_scan(); (void)keys_down();
    north_film_scene = 0; north_film_frame = 0;
    for (int sc = 0; sc < 5 && !skipped; sc++) {
        int len = FILM_LEN[sc];
        if (sc == 1) {                /* the drive-by and the crew walk need the block built */
            build_district();
            cur = 0; dd = &DIST[0];
            bgm_start(3);
        }
        for (int t = 0; t < len; t++) {
            north_film_scene = sc; north_film_frame = t;
            frame++; input_scan();
            if ((sc > 0 || t >= FILM_SKIP_ARM) && (keys_down() & (KEY_START | KEY_A | KEY_B | KEY_TOUCH))) { skipped = 1; break; }
            night_dim = (sc == 1 || sc == 3) ? 168 : 0;      /* the street stays night; the rooms and close-ups stay lit */
            switch (sc) {
            case 0: film_scene1(t, len); break;
            case 1: film_scene2(t, len); break;
            case 2: film_scene3(t, len); break;
            case 3: film_scene4(t, len); break;
            default: film_scene5(t, len); break;
            }
            if (sc == 4) {
                if (t < FILM_WHITE) film_card_draw(ui_back, sc, t);
                else if (t < FILM_FADE) { u16 c = RGB15(31, 31, 31) | BIT(15); for (int i = 0; i < 256 * 192; i++) ui_back[i] = c; }
                else {
                    int v = 31 - (t - FILM_FADE) * 31 / 20; if (v < 0) v = 0;
                    u16 c = RGB15(v, v, v) | BIT(15);
                    for (int i = 0; i < 256 * 192; i++) ui_back[i] = c;
                }
            } else film_card_draw(ui_back, sc, t);
            ui_flip(subfb);
            swiWaitForVBlank();
        }
    }
    north_film_scene = -1; north_film_frame = -1;
    film_card_scene = -1;
    night_dim = 168;
    north_sky_on = 0;
    bgm_stop();
    for (int y = 0; y < 192; y++) fill_rect(ui_back, 0, y, 256, y + 1, 0);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glClearColor(0, 0, 0, 31);
    glFlush(0);
    swiWaitForVBlank();
    film_looks_free();
}

void north_intro_play(u16 *subfb) { north_film_play(subfb); }

/* The boot front end: the opening film after the NOTAREAL mark, then the title screen until START/A/touch.
 * Returns when the block should load. */
int north_front_run(u16 *subfb)
{
    who_player = C_JOE;
    cur = 0; dd = &DIST[0];
    clock_min = 22 * 60 + 40;
    studio_boot();
    bgm_stop();
#ifdef SCENE_TEST
    scene_test(subfb);               /* test build only: jump straight into a scene */
    for (;;) { swiWaitForVBlank(); input_scan(); }
#endif
    north_film_play(subfb);          /* the opening film: five crime beats, then the title screen */
    cur = 0; dd = &DIST[0];
    build_district();
    bgm_start(0);
    car_park();
    float t = 0;
    for (;;) {
        frame++; input_scan();
        for (int i = 0; i < nn; i++) npc_update(&N[i], i, 0, 18);
        float an = 0.55f + sinf(t * 0.006f) * 0.42f;
        float rad = 15.0f - sinf(t * 0.004f) * 2.6f;
        north_shot_draw(sinf(an) * rad, 5.4f + sinf(t * 0.005f) * 0.8f, cosf(an) * rad, 0.0f, 1.9f, 0.0f, 0.8f, 5.5f, 0, 0);
        north_title_ui(ui_back, frame);
        ui_flip(subfb);
        swiWaitForVBlank();
        t += 1.0f;
        if (keys_down() & (KEY_START | KEY_A | KEY_TOUCH)) { sfx(SFX_OK); break; }
    }
    /* the title is done: hand over to the block */
    bgm_stop();
    world_tex_free(-1);
    glClearColor(4, 4, 8, 31);
    return 0;
}
