// ICW open world: three districts joined by bus stops and the farm truck.
//   Lakewood (Convenience Store / Hounds / ICW), Prince Royal Plaza (Goodwill), Moonlight Holler (the farm games).
// 3D on the top screen, the phone (map, goal, dialogue) on the bottom. Every building has a marked door.
#include "icw.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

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
#include "fa_barn_bin.h"
#include "fa_farmhouse_bin.h"
#include "w_grass_bin.h"
#include "w_road_bin.h"
#include "w_road_ew_bin.h"
#include "w_walk_bin.h"
#include "w_field_bin.h"
#include "font_ui_bin.h"
#include "font_big_bin.h"

#define CC_RGB(r, g, b) RGB15((r) >> 3, (g) >> 3, (b) >> 3)
void camera_reset(void) {}
int world_story;
const char *world_goal;
const Look *town_look(int i);
void room_run(u16 *sub, int player, int id);
void arcade_free(u16 *sub, int cab, int free);
extern int has_handheld;

enum { K_MATCH, K_HOLO, K_JOE, K_ROOM };
typedef struct { float x0, z0, x1, z1, h; const void *tex; u8 r, g, b, face; const char *name; u8 kind, arg; } Bldg;   // face 0: door on the south wall, 1: north
typedef struct { float x, z; const char *label, *msg; u8 to; float ax, az; u8 need; } Exit;   // need: 1 + the story unlock that opens it, 0 always open
typedef struct { u8 cast; float x, z; const char *name; const char *lines[4]; } NpcDef;                              // cast >= 100: townsperson
typedef struct { const char *name; int ground; const Bldg *b; int nb; const Exit *e; int ne; const NpcDef *n; int nn; u8 sky[3]; int bgm; float sx, sz; } District;
#define N_(a) (int)(sizeof a / sizeof a[0])

// ---------------------------------------------------------------- Lakewood
static const Bldg B_LW[] = {
    { -34, -38, -8, -12, 9.0f, fa_arena_bin, 96, 100, 112, 0, "ICW ARENA", K_MATCH, 0 },
    { 8, -22, 24, -10, 5.0f, fa_cardshop_bin, 60, 50, 90, 0, "HOLO HITS", K_HOLO, 0 },
    { 27, -22, 38, -10, 4.5f, fa_vane_bin, 150, 140, 150, 0, "DR. VANE", K_ROOM, 2 },
    { -24, 12, -6, 24, 4.5f, fa_quickmart_bin, 230, 226, 216, 1, "QUICK MART", K_ROOM, 0 },
    { 9, 14, 19, 24, 4.0f, fa_house_bin, 170, 180, 168, 1, "JOE'S HOUSE", K_JOE, 0 },
    { 22, 12, 38, 26, 4.5f, fa_walton_bin, 196, 200, 210, 1, "WALTON MARKET", K_ROOM, 1 },
};
static const Exit E_LW[] = { { 36, -6, "BUS STOP", "Route 2 to Prince Royal Plaza. A: ride the bus.", 1, -34, 9 },
                             { -36, -6, "STEVE'S TRUCK", "The farm truck, engine running. A: ride out to Moonlight Holler.", 2, 0, 28 },
                             { 0, 31, "SOUTH GATE", "A farm track runs south under a wooden gate.", 3, 0, -28, 1 + UN_STEVE } };
static const NpcDef N_LW[] = {
    { C_CLIFF, -18, -8, "CLIFF", { "There you are! Doors open at seven.", "I booked a great show tonight. I think. I booked something.", "Wait, is tonight Tuesday? Doesn't matter. Wrestle good.", "Head in the big doors when you're ready." } },
    { C_HEATHER, 12, -6, "HEATHER", { "Hey! Tip: hold R and tap A for a running clothesline.", "Taunting fills your spirit bar. A full bar means your finisher.", "Heels only cheat when the ref looks away. Watch for it.", "Every building's open. Look for the yellow ENTER sign over the door." } },
    { C_JOE, 15, 10, "JOE", { "Oh. It's you. Were you following me?", "Kidding. Mostly. You going to the show tonight?", "I set a high score on Hounds and somebody unplugged it.", "That's not a coincidence. Think about it." } },
    { 100, -8, -6, "FAN", { "No way! Can I get a picture after the show?", "I drove from Tacoma for this.", "", "" } },
    { 101, -26, -6, "FAN", { "I heard on a wrestling podcast this place is the real deal.", "They said indie shows are where it's at now.", "", "" } },
    { 102, 4, 6, "FAN", { "Viper stole my nachos last week. Allegedly.", "Somebody beat him for me, okay?", "", "" } },
    { 103, -12, 8, "FAN", { "Quick Mart's got two-for-one hot dogs tonight.", "Ringside seats smell like mustard. Worth it.", "", "" } },
    { 104, 30, 8, "COMMUTER", { "Bus to the plaza comes every ten minutes. Goodwill, the buffet, Shawn's.", "The farm truck's on the west end if you want Moonlight Holler.", "", "" } },
};
// ---------------------------------------------------------------- Prince Royal Plaza (the Goodwill strip)
static const Bldg B_PZ[] = {
    { -38, -30, -26, -12, 5.0f, fa_binmart_bin, 190, 190, 196, 0, "BINMART", K_ROOM, 4 },
    { -26, -30, -16, -12, 4.5f, fa_daycare_bin, 230, 220, 190, 0, "DAYCARE", K_ROOM, 5 },
    { -16, -32, 6, -12, 6.0f, fa_goodwill_bin, 200, 196, 186, 0, "GOODWILL", K_ROOM, 3 },
    { 6, -30, 18, -12, 5.0f, fa_shawns_bin, 120, 90, 70, 0, "SHAWN'S", K_ROOM, 6 },
    { 18, -30, 28, -12, 4.5f, fa_buffet_bin, 210, 190, 150, 0, "BUFFET", K_ROOM, 7 },
    { 28, -30, 38, -12, 4.5f, fa_pizza_bin, 220, 210, 190, 0, "PIZZA", K_ROOM, 8 },
};
static const Exit E_PZ[] = { { -36, 9, "BUS STOP", "Route 2 back to Lakewood. A: ride the bus.", 0, 33, -5.5f },
                             { 2, 12, "DONATION BELL", "The drive-thru drop-off. Drive over the bell and Cody comes out for the box. A: ding it.", 255, 0, 0 } };
static const NpcDef N_PZ[] = {
    { 100, -4, -8, "CODY", { "Oh. Hey. I'm on carts. Somebody rang the donation bell nine times.", "It was me. I was testing it.", "", "" } },
    { 101, 12, -8, "SHOPPER", { "Shawn's has air hockey in the back. And those little Italian toys.", "My kid has five. The sixth one is ruining my life.", "", "" } },
    { 102, 22, -6, "REGULAR", { "Buffet's eight bucks. Wrestlers eat double.", "I saw the big Boston fella clear the crab rangoon. Twice.", "", "" } },
    { 103, -30, -6, "BIN DIVER", { "Binmart restocks at noon. I've been here since six.", "Found a wrestling belt in there once. Paper plates. Still counts.", "", "" } },
    { 104, -20, 2, "PARENT", { "Daycare lets out at five. The kids all play wrestling now.", "Mine does the Forehead Tap on the dog.", "", "" } },
};
// ---------------------------------------------------------------- Moonlight Holler
static const Bldg B_FM[] = {
    { -30, -30, -12, -14, 8.0f, fa_barn_bin, 170, 40, 40, 0, "THE BARN", K_ROOM, 9 },
    { 12, -26, 26, -14, 4.5f, fa_farmhouse_bin, 236, 230, 210, 0, "FARMHOUSE", K_ROOM, 10 },
};
static const Exit E_FM[] = { { 0, 34, "STEVE'S TRUCK", "The truck back to Lakewood. A: ride into town.", 0, -33, -5.5f },
                             { 30, 6, "THE WINDMILL", "It still turns. Some days that's enough. Somebody scratched DIRT ROAD BRAWLER CHAMP '94 into the post.", 255, 0, 0 },
                             { -6, 14, "THE DIRT ROAD", "The old brawling spot. The grass never grew back. The cabinet's in the barn.", 255, 0, 0 } };
static const NpcDef N_FM[] = {
    { C_REBECCA, 16, -10, "REBECCA", { "Welcome to Moonlight Holler. Mind the guinea pigs. They run the place.", "I work Goodwill mornings and the ring on weekends. The farm gets what's left.", "Harvest Brawl's in the barn. The whole town comes.", "" } },
    { C_STEVE, -18, -10, "STEVE", { "Corn came in at half this year.", "Wrestling pays the feed bill. So does the Dirt Road Brawler cabinet, a quarter at a time.", "", "" } },
    { 102, 4, 4, "NEIGHBOR", { "Best eggs in the county. Worst roads.", "That windmill's been turning since before the plaza was a plaza.", "", "" } },
};
// ---------------------------------------------------------------- The South Farm (opens when Steve's story is finished)
// Steve and Rebecca's own place: a brown and white trailer, a small garden and a chicken farm, the way
// Super Moonlight Holler has one. It sits south of Lakewood's main road crossing, behind the wooden gate.
static const Bldg B_SF[] = {
    { -15, -22, -2, -12, 3.4f, fa_trailer_bin, 150, 108, 82, 0, "STEVE & REBECCA", K_ROOM, 11 },
    { 10, -24, 20, -15, 3.2f, fa_barn_bin, 172, 54, 40, 0, "CHICKEN COOP", K_ROOM, 12 },
};
static const Exit E_SF[] = { { 0, -32, "THE WOODEN GATE", "The track back to Lakewood. A: walk north through the gate.", 0, 0, 28 },
                             { 22, 22, "THE OLD WELL", "The bucket still comes up wet. Rebecca says that is the whole farm in one sentence.", 255, 0, 0 } };
static const NpcDef N_SF[] = {
    { C_STEVE, -8, -6, "STEVE", { "Coffee's on. It's always on. Rebecca says that's the whole farm in one sentence.", "We bought this piece after the last season. Corn in the north field, hens in the yard.", "Best eggs in the county. Worst road. Same as always.", "" } },
    { C_REBECCA, -3, -3, "REBECCA", { "Welcome to the farm. Mind the hens. They own the place now.", "That trailer is brown and white because Steve painted it. Twice. Wrong both times.", "The garden's just tomatoes and peppers. And one sunflower with an attitude.", "" } },
    { 102, 6, 4, "FARMHAND", { "The hens lay in the morning. The rooster does his talking at four.", "Rebecca's the boss out here. Steve thinks he is. It's cute.", "", "" } },
    { 103, 14, 8, "HEN", { "Bawk.", "", "", "" } },
};
// ---------------------------------------------------------------- the second place at the end of each town road
// One more place for each of the four districts. The car drives to the end of the road and arrives here; the road
// runs back to the town it belongs to. Same data style as above, so the phone map, the doors and the prompts all work.
static const Bldg B_R1[] = {
    { -32, -24, -12, -12, 4.5f, fa_quickmart_bin, 214, 190, 150, 0, "ROUTE 9 DINER", K_ROOM, 0 },
    { 6, -26, 20, -14, 4.2f, fa_vane_bin, 150, 150, 164, 0, "GAS AND GARAGE", K_ROOM, 2 },
    { 24, 12, 36, 22, 3.4f, fa_trailer_bin, 150, 108, 82, 1, "MOTEL OFFICE", K_ROOM, 11 },
};
static const Exit E_R1[] = { { 0, 36, "THE ROAD BACK", "The road runs north to Lakewood. Drive to the end of it.", 0, -21, -5 } };
static const NpcDef N_R1[] = {
    { 100, -3, 4, "TRUCKER", { "Diesel is cheaper here than at the plaza.", "The diner does a chicken fried steak the size of a hubcap.", "", "" } },
    { 101, 6, 2, "MECHANIC", { "Your truck is fine. Your alignment is a rumour.", "That road north will shake the fillings out of you.", "", "" } },
};
static const Bldg B_R2[] = {
    { -34, -22, -18, -10, 4.0f, fa_binmart_bin, 190, 190, 196, 0, "STORAGE 1-12", K_ROOM, 4 },
    { 4, -24, 20, -12, 4.4f, fa_shawns_bin, 120, 96, 74, 0, "HAUL YARD", K_ROOM, 6 },
};
static const Exit E_R2[] = { { 34, 4, "THE ROAD BACK", "East again to Prince Royal Plaza. Drive to the end of the road.", 1, -5, -6 } };
static const NpcDef N_R2[] = {
    { 102, -2, 2, "WATCHMAN", { "Twelve units. Eleven locks. One key, and I lost it.", "The Goodwill gets the good stuff. This yard gets the mattresses.", "", "" } },
};
static const Bldg B_R3[] = {
    { -30, -26, -16, -14, 4.0f, fa_barn_bin, 172, 54, 40, 0, "BAIT AND TACKLE", K_ROOM, 12 },
    { 10, 8, 24, 20, 3.6f, fa_farmhouse_bin, 236, 230, 210, 1, "CREEK HOUSE", K_ROOM, 10 },
};
static const Exit E_R3[] = { { 0, -36, "THE ROAD BACK", "North to Moonlight Holler. Drive to the end of the road.", 2, 0, 26 } };
static const NpcDef N_R3[] = {
    { 102, -4, 2, "FISHERMAN", { "Creek is up. Bass do not care.", "The bridge is covered because the cows used it before the trucks did.", "", "" } },
};
static const Bldg B_R4[] = {
    { -28, -26, -14, -14, 6.0f, fa_barn_bin, 160, 60, 44, 0, "HAY BARN", K_ROOM, 9 },
    { 12, -24, 22, -14, 3.2f, fa_barn_bin, 172, 54, 40, 0, "SILO SHED", K_ROOM, 12 },
};
static const Exit E_R4[] = { { 0, -36, "THE FARM GATE", "North to the South Farm. Drive to the end of the road.", 3, 0, -28 } };
static const NpcDef N_R4[] = {
    { C_REBECCA, 2, 4, "REBECCA", { "This is the far field. The hens will not come out here.", "Good hay year. Bad road year. Same as always.", "", "" } },
};
static const District DIST[8] = {
    { "LAKEWOOD", 0, B_LW, N_(B_LW), E_LW, N_(E_LW), N_LW, N_(N_LW), { 12, 16, 26 }, 1, -21, -5 },
    { "PRINCE ROYAL PLAZA", 1, B_PZ, N_(B_PZ), E_PZ, N_(E_PZ), N_PZ, N_(N_PZ), { 16, 22, 30 }, 1, -5, -6 },
    { "MOONLIGHT HOLLER", 2, B_FM, N_(B_FM), E_FM, N_(E_FM), N_FM, N_(N_FM), { 22, 20, 18 }, 3, 0, 26 },
    { "THE SOUTH FARM", 3, B_SF, N_(B_SF), E_SF, N_(E_SF), N_SF, N_(N_SF), { 8, 15, 22 }, 3, 0, -28 },
    { "ROUTE 9 TRUCK STOP", 4, B_R1, N_(B_R1), E_R1, N_(E_R1), N_R1, N_(N_R1), { 20, 17, 15 }, 1, 0, 28 },
    { "PLAZA STORAGE YARD", 4, B_R2, N_(B_R2), E_R2, N_(E_R2), N_R2, N_(N_R2), { 18, 19, 22 }, 1, 0, 26 },
    { "HOLLER CREEK BRIDGE", 4, B_R3, N_(B_R3), E_R3, N_(E_R3), N_R3, N_(N_R3), { 22, 21, 17 }, 3, 0, 26 },
    { "THE FAR FIELD", 4, B_R4, N_(B_R4), E_R4, N_(E_R4), N_R4, N_(N_R4), { 10, 16, 21 }, 3, 0, 26 },
};

/* the car and the road out of each place.
 * end: 0 north (z=-40), 1 south (z=+40), 2 east (x=+40), 3 west (x=-40). axis: 0 the road runs north-south, 1 east-west.
 * to: the place reached by driving to that end. A pair points at each other with opposite ends, so the car always
 * arrives at the far end of the other place's road, facing in. */
typedef struct { float carx, carz, cara, lane; u8 end, axis, to; } Road;   // lane: the road centre across the axis
static const Road ROAD[8] = {
    { 2.2f, 8.0f, 180, 0, 0, 0, 4 },    // Lakewood: car by the crossroads, the road leaves north
    { 0.0f, 18.0f, 90, 18, 3, 1, 5 },    // Plaza: car on the strip road, the road leaves west
    { 2.0f, 20.0f, 180, 0, 1, 0, 6 },    // Holler: car on the farm lane, the road leaves south
    { -1.8f, 2.0f, 0, 0, 0, 0, 7 },      // South Farm: car on the lane, the road leaves north
    { 2.0f, 30.0f, 180, 0, 1, 0, 0 },    // Route 9: the road leaves south, back to Lakewood
    { 0.0f, 2.0f, 90, 0, 2, 1, 1 },      // Storage yard: the road leaves east, back to the plaza
    { 0.0f, -30.0f, 0, 0, 0, 0, 2 },     // Creek bridge: the road leaves north, back to the holler
    { 0.0f, 30.0f, 180, 0, 1, 0, 3 },    // Far field: the road leaves south, back to the farm
};

// ---------------------------------------------------------------- runtime state
typedef struct { const Look *lk; float x, z, yaw, hx, hz, walk, speed; int timer; const NpcDef *d; } Npc;
static Npc N[10];
static int nn, cur;
static const District *dd;
static int tGrass, tRoad, tRoadEW, tWalk, tField, btex[8][8];

/* A finished story changes a shop: the sign on the building, the name on the phone map and the door prompt
 * all come from here, so they can never disagree. */
static const char *bname(const Bldg *b)
{
    if ((unlocks[UN_REBECCA]) && !strcmp(b->name, "BINMART")) return "FRIENDSHIP BRACELETS";
    if ((unlocks[UN_AUSTIN]) && !strcmp(b->name, "DR. VANE")) return "HDL OFFICE";
    if ((unlocks[UN_SQUID]) && !strcmp(b->name, "HOLO HITS")) return "HOLO HITS COMICS";
    return b->name;
}
static const char *bname_map(const Bldg *b)      // the phone map has room for a short label
{
    if (!strcmp(b->name, "STEVE & REBECCA")) return "TRAILER";
    if (!strcmp(b->name, "CHICKEN COOP")) return "COOP";
    if (!strcmp(b->name, "BINMART") && unlocks[UN_REBECCA]) return "JEWELRY";
    if (!strcmp(b->name, "DR. VANE") && unlocks[UN_AUSTIN]) return "HDL";
    if (!strcmp(b->name, "HOLO HITS") && unlocks[UN_SQUID]) return "COMICS";
    return bname(b);
}
static const void *btex_for(const Bldg *b)
{
    if ((unlocks[UN_REBECCA]) && !strcmp(b->name, "BINMART")) return fa_binmart_jewel_bin;
    if ((unlocks[UN_AUSTIN]) && !strcmp(b->name, "DR. VANE")) return fa_vane_hdl_bin;
    if ((unlocks[UN_SQUID]) && !strcmp(b->name, "HOLO HITS")) return fa_cardshop_som_bin;
    return b->tex;
}
static u32 wpool[26000];
static const u32 *dl_ground[8], *dl_bldg[8], *dl_props;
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
}
static void del_tex(int *t) { if (*t) { glDeleteTextures(1, t); *t = 0; } }
static void world_tex_free(int keep_district)
{
    for (int d = 0; d < 8; d++) if (d != keep_district) for (int i = 0; i < 8; i++) del_tex(&btex[d][i]);
    if (keep_district < 0) { del_tex(&tGrass); del_tex(&tRoad); del_tex(&tRoadEW); del_tex(&tWalk); del_tex(&tField); }
}

static void build_district(void)
{
    world_tex_free(cur);
    world_tex_load();
    rec_pool(wpool);
    for (gq = 0; gq < 4; gq++) {
        gox = QC[gq][0]; goz = QC[gq][1];
        rec_begin();
        poly(31, 0);
        int g = dd->ground;
        static const float CUT0[11][4] = { { -40, -7, 40, -4 }, { -40, 4, 40, 7 }, { -7, -40, -4, -7 }, { 4, -40, 7, -7 }, { -7, 7, -4, 40 }, { 4, 7, 7, 40 },
                                           { -24, 7, -7, 12 }, { 22, 7, 38, 12 }, { -40, -4, 40, 4 }, { -4, -40, 4, -4 }, { -4, 4, 4, 40 } };
        static const float CUT1[4][4] = { { -40, -12, 40, -9 }, { -40, 14, 40, 22 }, { -40, -9, 40, 10 }, { -1, 10.4f, 5, 13.6f } };
        static const float CUT2[6][4] = { { -38, 4, -10, 36 }, { 10, 12, 24, 36 }, { -3, -12, 3, 40 }, { 26, 16, 39, 38 }, { -8, 12, -4, 16 }, { -40, -40, -39.99f, -39.99f } };
        static const float CUT3[1][4] = { { -3.5f, -40, 3.5f, 40 } };
        static const float CUTV[1][4] = { { -4.2f, -40, 4.2f, 40 } };      /* second place: the road runs north-south */
        static const float CUTH[1][4] = { { -40, -4.2f, 40, 4.2f } };      /* second place: the road runs east-west */
        BIND(tGrass); BEGIN(GL_QUADS); C(230, 240, 220);
        if (g == 0) grass_cut(CUT0, 11, 8); else if (g == 1) grass_cut(CUT1, 4, 8); else if (g == 2) grass_cut(CUT2, 5, 8);
        else if (g == 3) grass_cut(CUT3, 1, 8); else grass_cut(ROAD[cur].axis ? CUTH : CUTV, 1, 8);
        END();
        if (g == 0) {
            BIND(tWalk); BEGIN(GL_QUADS); C(255, 255, 255);
            gquad(-40, -7, 40, -4, 0, 12); gquad(-40, 4, 40, 7, 0, 12); gquad(-7, -40, -4, -7, 0, 12); gquad(4, -40, 7, -7, 0, 12);
            gquad(-7, 7, -4, 40, 0, 12); gquad(4, 7, 7, 40, 0, 12); gquad(-24, 7, -7, 12, 0, 12); gquad(22, 7, 38, 12, 0, 12); END();
            BIND(tRoadEW); BEGIN(GL_QUADS); gquad(-40, -4, 40, 4, 0, 8); END();
            BIND(tRoad); BEGIN(GL_QUADS); gquad(-4, -40, 4, -4, 0, 8); gquad(-4, 4, 4, 40, 0, 8); END();
            BIND(0);
            for (int i = -3; i <= 3; i++) { if (i == 0) continue; gtree(i * 9.0f + 2, -8.5f, 1.0f); }
            for (int i = -2; i <= 2; i++) { gbox(i * 12.0f - 0.08f, 0, -4.6f, i * 12.0f + 0.08f, 5.0f, -4.4f, 80, 80, 90); gbox(i * 12.0f - 0.3f, 5.0f, -4.8f, i * 12.0f + 0.3f, 5.2f, -4.0f, 255, 240, 200); }
            gbox(-27, 0, -10.5f, -22.5f, 2.6f, -8.8f, 200, 200, 210); gbox(-27, 0, -10.4f, -26.0f, 2.0f, -8.9f, 150, 20, 30);      // ring truck
            gbox(8.0f, 0, 11.0f, 10.0f, 0.5f, 13.0f, 150, 120, 84);                                                                // Joe's mini ramp
            gbox(35, 0, -7.6f, 37, 2.4f, -7.4f, 60, 110, 200); gbox(34.8f, 2.4f, -7.8f, 37.2f, 2.5f, -6.4f, 60, 110, 200);              // bus shelter
            gbox(-38, 0, -8.8f, -34.4f, 1.3f, -7.2f, 170, 40, 40); gbox(-37.2f, 1.3f, -8.7f, -35.8f, 2.0f, -7.3f, 150, 30, 30);          // Steve's truck
            gbox(-2.7f, 0, 30.4f, -2.3f, 2.4f, 30.8f, 130, 96, 58); gbox(2.3f, 0, 30.4f, 2.7f, 2.4f, 30.8f, 130, 96, 58);             // the south gate
            gbox(-2.8f, 2.2f, 30.4f, 2.8f, 2.5f, 30.8f, 150, 112, 66);
            gbox(-2.8f, 0.6f, 30.5f, 2.8f, 0.8f, 30.7f, 150, 112, 66);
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
            BIND(tRoad); BEGIN(GL_QUADS); C(214, 180, 130); gquad(-3, -12, 3, 40, 0, 8); END();
            BIND(0);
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
        } else {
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
            } else {                                                               // FAR FIELD: hay, a silo, a water trough
                for (int i = 0; i < 7; i++) gbox(-26.0f + i * 7.0f, 0, 14.0f, -24.0f + i * 7.0f, 1.3f, 16.0f, 200, 176, 96);
                gbox(24.0f, 0, -6.0f, 30.0f, 7.0f, 0.0f, 190, 190, 196); gbox(23.8f, 7.0f, -6.2f, 30.2f, 7.6f, 0.2f, 150, 150, 156);
                gbox(-12.0f, 0, 6.0f, -8.0f, 0.7f, 8.0f, 120, 120, 126); gbox(-11.6f, 0.2f, 6.4f, -8.4f, 0.6f, 7.6f, 60, 110, 150);
                gbox(-24.0f, 0, -6.0f, -23.6f, 4.6f, -5.6f, 96, 70, 50);
            }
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
    rec_pool(NULL);
    nn = dd->nn;
    for (int i = 0; i < nn; i++) {
        const NpcDef *d = &dd->n[i];
        N[i] = (Npc){ .lk = d->cast < 100 ? cast_look(d->cast) : town_look(d->cast - 100), .x = d->x, .z = d->z, .hx = d->x, .hz = d->z, .yaw = 180, .timer = 60 + i * 37, .d = d };
    }
    glClearColor(dd->sky[0], dd->sky[1], dd->sky[2], 31);
    bgm_start(dd->bgm);
}

static void door_pos(const Bldg *b, float *x, float *z) { *x = (b->x0 + b->x1) / 2; *z = b->face == 0 ? b->z1 + 0.9f : b->z0 - 0.9f; }

// ---------------------------------------------------------------- phone (bottom screen)
static u16 *sub;
static u16 mapbuf[256 * 192];
static int talk_npc = -1, talk_line, talk_chars, prompt_door = -1, prompt_exit = -1;
/* The show night: what the last match paid, and the belt once three shows are won. The belt lives for the
 * session; the purse goes into the save with the rest of the money. */
static int show_wins, has_belt, show_msg_t;
static char show_msg[40], show_sub[40] = "THE CARD IS OPEN TONIGHT";
/* the pickup: one car, parked in the place you are in. Declared here because the phone draws its prompt. */
typedef struct { float x, z, a, speed; } Car;
static Car car;
static int in_car, near_car, road_moved;
#define MX(x) (128 + (int)((x) * 2.6f))
#define MY(z) (96 + (int)((z) * 1.6f))

static void phone_static(void)
{
    u16 *fb = mapbuf;
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(2, 3, 6));
    fill_rect(fb, 0, 0, 256, 20, RGB15(4, 5, 10)); fill_rect(fb, 0, 20, 256, 21, RGB15(29, 23, 7));
    draw_text(fb, font_ui_bin, 6, 4, dd->name, RGB15(26, 27, 31));
    fill_rect(fb, 4, 24, 252, 166, dd->ground == 2 ? RGB15(9, 13, 6) : RGB15(6, 12, 6));
    if (dd->ground == 0) { fill_rect(fb, 4, MY(-4), 252, MY(4), RGB15(8, 8, 10)); fill_rect(fb, MX(-4), 24, MX(4), 166, RGB15(8, 8, 10)); }
    if (dd->ground == 1) { fill_rect(fb, 4, MY(-9), 252, MY(10), RGB15(6, 6, 8)); fill_rect(fb, 4, MY(14), 252, MY(22), RGB15(9, 9, 11)); }
    if (dd->ground == 2) { fill_rect(fb, MX(-3), MY(-12), MX(3), 166, RGB15(18, 14, 9)); fill_rect(fb, MX(26), MY(16), 252, 160, RGB15(6, 12, 22)); }
    if (dd->ground == 3) { fill_rect(fb, MX(-3), 24, MX(3), 166, RGB15(18, 14, 9));                                                     // farm lane
                           fill_rect(fb, MX(-14), MY(17), MX(-3), MY(20), RGB15(24, 18, 8)); fill_rect(fb, MX(6), MY(2), MX(21), MY(17), RGB15(14, 22, 12)); }
    if (dd->ground == 4) {                                                                                                               // back road out of town
        if (ROAD[cur].axis) fill_rect(fb, 4, MY(-4), 252, MY(4), RGB15(18, 14, 9)); else fill_rect(fb, MX(-4), 24, MX(4), 166, RGB15(18, 14, 9));
        fill_rect(fb, MX(car.x) - 1, MY(car.z) - 1, MX(car.x) + 2, MY(car.z) + 2, RGB15(28, 8, 8));
    }
    for (int i = 0; i < dd->nb; i++) {
        const Bldg *b = &dd->b[i];
        int x0 = MX(b->x0), x1 = MX(b->x1), y0 = MY(b->z0), y1 = MY(b->z1);
        if (y0 < 24) y0 = 24;
        fill_rect(fb, x0, y0, x1 - 1, y1, CC_RGB(b->r * 2 / 3, b->g * 2 / 3, b->b * 2 / 3));
        float dx, dz; door_pos(b, &dx, &dz); fill_rect(fb, MX(dx) - 2, MY(dz) - 2, MX(dx) + 2, MY(dz) + 2, RGB15(31, 28, 8));
        const char *nm = bname_map(b); char sh[10];
        if (text_width(font_ui_bin, nm) > x1 - x0 - 2) { int k = (x1 - x0) / 7; if (k > 9) k = 9; strncpy(sh, nm, k); sh[k] = 0; nm = sh; }
        draw_text_c(fb, font_ui_bin, (x0 + x1) / 2, (y0 + y1) / 2 - 6, nm, RGB15(31, 31, 31));
    }
    for (int i = 0; i < dd->ne; i++) fill_rect(fb, MX(dd->e[i].x) - 2, MY(dd->e[i].z) - 2, MX(dd->e[i].x) + 3, MY(dd->e[i].z) + 3, dd->e[i].to == 255 ? RGB15(20, 20, 24) : RGB15(10, 28, 14));
    fill_rect(fb, 0, 170, 256, 192, RGB15(3, 3, 7)); fill_rect(fb, 0, 170, 256, 171, RGB15(29, 23, 7));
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

static void phone_draw(float px, float pz, float pyaw)
{
    u16 *fb = ui_back;
    memcpy(fb, mapbuf, sizeof mapbuf);
    char b[24]; sprintf(b, "$%d", money); draw_text(fb, font_ui_bin, 214, 4, b, RGB15(31, 26, 8));
    if (has_belt) draw_text(fb, font_ui_bin, 150, 4, "CHAMP", RGB15(31, 22, 4));
    for (int i = 0; i < nn; i++) { int x = MX(N[i].x), y = MY(N[i].z); fill_rect(fb, x - 1, y - 1, x + 2, y + 2, N[i].d->cast < 100 ? RGB15(31, 26, 6) : RGB15(24, 24, 28)); }
    int x = MX(px), y = MY(pz);
    fill_rect(fb, x - 2, y - 2, x + 3, y + 3, RGB15(8, 20, 31));
    int fx = x + (int)(sinf(pyaw / 57.3f) * 6), fy = y + (int)(cosf(pyaw / 57.3f) * 4);
    fill_rect(fb, fx - 1, fy - 1, fx + 1, fy + 1, RGB15(31, 31, 31));
    if (talk_npc >= 0 || prompt_door >= 0 || prompt_exit >= 0) { fill_rect(fb, 4, 108, 252, 168, RGB15(1, 1, 3)); fill_rect(fb, 4, 108, 252, 109, RGB15(29, 23, 7)); }
    if (talk_npc >= 0) {
        const NpcDef *d = N[talk_npc].d; int tx = 10;
        if (d->cast < 100) { const u16 *pp = cast_portrait(d->cast); for (int yy = 0; yy < 46; yy++) for (int xx = 0; xx < 46; xx++) fb[(116 + yy) * 256 + 8 + xx] = pp[yy * 46 + xx] | BIT(15); tx = 60; }
        draw_text(fb, font_big_bin, tx, 111, d->name, RGB15(31, 26, 8));
        wrap_text(fb, tx, 131, 246 - tx, d->lines[talk_line], talk_chars, RGB15(31, 31, 31));
        draw_text(fb, font_ui_bin, 6, 175, "A: NEXT", RGB15(20, 21, 27));
    } else if (prompt_door >= 0) {
        const Bldg *bd = &dd->b[prompt_door];
        draw_text_fit(fb, font_big_bin, 128, 111, bname(bd), RGB15(31, 26, 8), 240);
        wrap_text(fb, 10, 131, 236, bd->kind == K_MATCH ? (world_story ? "Your match is tonight. Ready?" : has_belt ? "The champ is home. Step in and work the main event." : "Tonight's card is open. Step in for a match.") : "The door's open.", 999, RGB15(31, 31, 31));
        draw_text(fb, font_ui_bin, 6, 175, "A: ENTER   B: BACK", RGB15(20, 21, 27));
    } else if (show_msg_t > 0) {                              /* back out of the curtain with the purse */
        fill_rect(fb, 4, 108, 252, 168, RGB15(1, 1, 3)); fill_rect(fb, 4, 108, 252, 109, RGB15(29, 23, 7));
        draw_text_c(fb, font_big_bin, 128, 126, show_msg, RGB15(31, 26, 8));
        draw_text_c(fb, font_ui_bin, 128, 148, has_belt ? "ICW CHAMPION" : show_sub, RGB15(31, 31, 31));
    } else if (prompt_exit >= 0) {
        const Exit *ex = &dd->e[prompt_exit];
        int locked = ex->need && !unlocks[ex->need - 1];
        draw_text(fb, font_big_bin, 10, 111, ex->label, RGB15(31, 26, 8));
        wrap_text(fb, 10, 131, 236, locked ? "A padlock and a chain. The gate opens for the farmer who finished his story." : ex->msg, 999, RGB15(31, 31, 31));
        draw_text(fb, font_ui_bin, 6, 175, (ex->to == 255 || locked) ? "B: BACK" : "A: GO   B: BACK", RGB15(20, 21, 27));
    } else if (world_story && world_goal) {
        fill_rect(fb, 4, 116, 252, 168, RGB15(1, 1, 3)); fill_rect(fb, 4, 116, 252, 117, RGB15(29, 23, 7));
        draw_text(fb, font_ui_bin, 10, 119, "GOAL", RGB15(31, 26, 8));
        wrap_text(fb, 10, 132, 236, world_goal, 999, RGB15(31, 31, 31));
        draw_text(fb, font_ui_bin, 6, 175, "A: TALK / ENTER   R: RUN   START: MENU", RGB15(20, 21, 27));
    } else if (in_car) {
        char sp2[28]; sprintf(sp2, "SPEED %d KMH", (int)(fabsf(car.speed) * 216.0f));
        fill_rect(fb, 4, 156, 252, 168, RGB15(1, 1, 3)); draw_text(fb, font_ui_bin, 10, 159, sp2, RGB15(31, 26, 8));
        draw_text(fb, font_ui_bin, 6, 175, "UP: GAS  DOWN: BRAKE  LEFT/RIGHT: STEER  A: OUT", RGB15(20, 21, 27));
    } else if (near_car) draw_text(fb, font_ui_bin, 6, 175, "A: DRIVE THE PICKUP   B: WALK ON", RGB15(31, 26, 8));
    else draw_text(fb, font_ui_bin, 6, 175, "A: TALK / ENTER   R: RUN   START: MENU", RGB15(20, 21, 27));
    ui_flip(sub);
}

static int blocked(float x, float z)
{
    if (x < -38.5f || x > 38.5f || z < -38.5f || z > 38.5f) return 1;
    for (int i = 0; i < dd->nb; i++) { const Bldg *b = &dd->b[i]; if (x > b->x0 - 0.4f && x < b->x1 + 0.4f && z > b->z0 - 0.4f && z < b->z1 + 0.4f) return 1; }
    return 0;
}

// ---------------------------------------------------------------- the pickup (the Convenience Store 64 car, in these units)
// The car is 4.2 long and 1.9 wide; car_free tests its four corners, so a wall stops the body, not a point in the middle.
static int car_free(float x, float z, float a)
{
    float s = sinf(a / 57.3f), c = cosf(a / 57.3f);
    for (int i = -1; i <= 1; i += 2) for (int j = -1; j <= 1; j += 2) {
        float wx = x + s * 1.9f * i - c * 0.85f * j, wz = z + c * 1.9f * i + s * 0.85f * j;
        if (blocked(wx, wz)) return 0;
    }
    return 1;
}
static void car_step(float gas, float brake, float steer)
{
    if (gas) car.speed += car.speed < 0 ? 0.060f : 0.030f;          // about 65 km/h at the top
    if (brake) car.speed -= car.speed > 0 ? 0.065f : 0.022f;         // the brake is also reverse
    if (!gas && !brake) car.speed *= 0.985f;
    if (car.speed > 0.30f) car.speed = 0.30f;
    if (car.speed < -0.10f) car.speed = -0.10f;
    float grip = fabsf(car.speed) > 0.12f ? 1.0f : fabsf(car.speed) / 0.12f;   // no turning on the spot
    if (car.speed < 0) grip = -grip;
    car.a += steer * 2.4f * grip;
    float nx = car.x + sinf(car.a / 57.3f) * car.speed, nz = car.z + cosf(car.a / 57.3f) * car.speed;
    if (car_free(nx, car.z, car.a)) car.x = nx; else car.speed *= -0.20f;      // a wall stops the car and rocks it back
    if (car_free(car.x, nz, car.a)) car.z = nz; else car.speed *= -0.20f;
}
static void car_park(void) { car.x = ROAD[cur].carx; car.z = ROAD[cur].carz; car.a = ROAD[cur].cara; car.speed = 0; }
static void car_draw(void)
{
    glPushMatrix();
    glTranslatef(car.x * SC, 0, car.z * SC);
    glRotateY(car.a);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
    glBindTexture(0, 0);
    box(-0.95f, 0.30f, -2.10f, 0.95f, 0.98f, 2.10f, 152, 36, 34);              // body
    box(-0.86f, 0.98f, 0.10f, 0.86f, 1.72f, 1.55f, 146, 32, 30);              // cab
    box(-0.78f, 1.12f, 1.50f, 0.78f, 1.66f, 1.58f, 96, 150, 186);             // windscreen
    box(-0.80f, 1.12f, 0.14f, 0.80f, 1.62f, 0.20f, 96, 150, 186);             // rear window
    box(-0.86f, 0.98f, -2.02f, 0.86f, 1.22f, 0.05f, 128, 30, 28);             // bed sides
    box(-0.86f, 0.98f, -2.02f, 0.86f, 1.06f, 0.05f, 110, 26, 24);             // bed floor
    for (int i = -1; i <= 1; i += 2) for (int j = -1; j <= 1; j += 2) {
        float wx0 = i > 0 ? 0.75f : -1.05f, wz0 = j > 0 ? 1.05f : -1.65f;
        box(wx0, 0, wz0, wx0 + 0.30f, 0.56f, wz0 + 0.60f, 42, 42, 46);
    }
    box(-0.80f, 0.55f, 2.08f, -0.45f, 0.82f, 2.14f, 250, 240, 190);          // headlights
    box(0.45f, 0.55f, 2.08f, 0.80f, 0.82f, 2.14f, 250, 240, 190);
    box(-0.80f, 0.55f, -2.12f, -0.45f, 0.82f, -2.06f, 220, 60, 50);           // tail lights
    box(0.45f, 0.55f, -2.12f, 0.80f, 0.82f, -2.06f, 220, 60, 50);
    glPopMatrix(1);
}
/* driving to the end of the road of this place loads its second place and puts the car on that road, facing in. */
static void road_travel(void)
{
    const Road *r = &ROAD[cur]; float lim = 34.0f; int hit = 0;   /* before the map edge stops the car, so the change always fires */
    if (r->axis == 0) { if (fabsf(car.x - r->lane) < 5.0f && ((r->end == 0 && car.z < -lim) || (r->end == 1 && car.z > lim))) hit = 1; }
    else { if (fabsf(car.z - r->lane) < 5.0f && ((r->end == 2 && car.x > lim) || (r->end == 3 && car.x < -lim))) hit = 1; }
    if (!hit) return;
    cur = r->to; dd = &DIST[cur];
    build_district(); phone_static();
    { const Road *n = &ROAD[cur]; float t = 33.0f;
      if (n->axis == 0) {
          car.x = n->lane;
          if (n->end == 0) { car.z = -t; car.a = 0; } else { car.z = t; car.a = 180; }
      } else {
          car.z = n->lane;
          if (n->end == 2) { car.x = t; car.a = 270; } else { car.x = -t; car.a = 90; }
      } }
    car.speed = 0.10f;
    in_car = 1; near_car = 0; road_moved = 1;
    talk_npc = -1; prompt_door = -1; prompt_exit = -1;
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

static void npc_update(Npc *n, int i, float px, float pz)
{
    if (i == talk_npc) { n->speed = 0; n->yaw = atan2f(px - n->x, pz - n->z) * 57.3f; return; }
    if (--n->timer <= 0) { n->timer = 120 + rand() % 240; if (rand() & 1) { float a = (rand() % 628) / 100.0f; n->hx = n->d->x + cosf(a) * 3; n->hz = n->d->z + sinf(a) * 3; } }
    float dx = n->hx - n->x, dz = n->hz - n->z, d = sqrtf(dx * dx + dz * dz);
    n->speed = 0;
    if (d > 0.3f) {
        float nx = n->x + dx / d * 0.018f, nz = n->z + dz / d * 0.018f;
        if (!blocked(nx, nz)) { n->x = nx; n->z = nz; n->speed = 0.018f; n->walk += 0.14f; n->yaw = atan2f(dx, dz) * 57.3f; }
        else { n->hx = n->x; n->hz = n->z; }
    }
}

// START menu: resume, the handheld (if owned), quit to title. Returns 1 to leave the world.
static int pause_menu(int player)
{
    static const char *G[9] = { "HOUNDS: DESERT OPS", "VIPER BROS", "PILLMAN", "LAST DREAM", "CRUISIN' THE PLANET", "DIRT ROAD BRAWLER", "TRIPLE T'S CARVED QUEST", "AIR HOCKEY", "JABRONI HAWK" };
    int sel = 0, mode = 0, dirty = 1;
    while (1) {
        int n = mode ? 9 : 3;
        if (dirty) {
            dirty = 0;
            u16 *fb = ui_back;
            for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3 + y / 40, 2 + y / 60, 7 + y / 26));
            fill_rect(fb, 0, 0, 256, 24, RGB15(8, 3, 14)); fill_rect(fb, 0, 24, 256, 26, RGB15(29, 23, 7));
            draw_text_c(fb, font_big_bin, 128, 4, mode ? "NOTAREAL POCKET" : "PAUSED", RGB15(31, 31, 31));
            for (int i = 0; i < n; i++) {
                const char *s = mode ? G[i] : i == 0 ? "RESUME" : i == 1 ? (has_handheld ? "PLAY THE HANDHELD" : "HANDHELD - $60 AT WALTON OR SHAWN'S") : world_story ? "(FINISH TONIGHT'S MATCH TO LEAVE)" : "QUIT TO TITLE";
                int y0 = mode ? 30 + i * 16 : 44 + i * 36, h = mode ? 15 : 28;
                fill_rect(fb, 12, y0, 244, y0 + h, i == sel ? RGB15(24, 18, 4) : RGB15(5, 5, 10));
                draw_text_c(fb, mode || i == 1 ? font_ui_bin : font_big_bin, 128, y0 + (h - 13) / 2, s, RGB15(31, 31, 31));
            }
            draw_text(fb, font_ui_bin, 6, 176, "TAP, OR UP/DOWN + A      B: BACK", RGB15(20, 21, 27));
            ui_flip(sub);
        }
        input_scan();
        u32 k = keys_down();
        int pick = -1;
        if (k & KEY_UP) { sel = (sel + n - 1) % n; dirty = 1; }
        if (k & KEY_DOWN) { sel = (sel + 1) % n; dirty = 1; }
        if (k & KEY_A) pick = sel;
        if (k & KEY_TOUCH) { touchPosition tp; touch_get(&tp); for (int i = 0; i < n; i++) { int y0 = mode ? 30 + i * 16 : 44 + i * 36, h = mode ? 15 : 28; if (tp.py >= y0 && tp.py < y0 + h) pick = i; } }
        if (k & (KEY_B | KEY_START)) { if (mode) { mode = 0; sel = 1; dirty = 1; } else return 0; }
        if (pick >= 0) {
            if (mode) {
                bgm_stop();
                if (pick == 8) jabroni_hawk(sub, player);          /* the skater rides on the handheld too */
                else arcade_free(sub, pick, 1);
                glClearColor(dd->sky[0], dd->sky[1], dd->sky[2], 31); bgm_start(dd->bgm); dirty = 1;
            }
            else if (pick == 0) return 0;
            else if (pick == 1) { if (has_handheld) { mode = 1; sel = 0; } dirty = 1; }
            else if (!world_story) return 1;
        }
        swiWaitForVBlank();
    }
}

void world_run(u16 *subfb, int player)
{
    sub = subfb;
#ifdef WORLD_START_DISTRICT
    cur = WORLD_START_DISTRICT;                     // test hook: boot straight into one district
#else
    cur = 0;
#endif
    dd = &DIST[cur];
    build_district();
    phone_static();
    const Look *me = cast_look(player);
    float px = dd->sx, pz = dd->sz, pyaw = 180, walk = 0, speed = 0;
    float camyaw = pyaw;
    talk_npc = -1; prompt_door = -1; prompt_exit = -1;
    in_car = 0; near_car = 0; car_park();
#ifdef WORLD_START_CAR
    car.z = 0; car.a = 180; in_car = 1;            // test hook: at the wheel, on the north road, facing its end
#endif
#ifdef WORLD_START_DOOR
    px = -21; pz = -9.4f; pyaw = 180;               // test hook: on the mat outside the ICW Arena door
#endif
    int quit = 0;

    while (!quit) {
        frame++;
        input_scan();
        u32 kd = keys_down(), kh = keys_held();
        int run = (kh & (KEY_R | KEY_B)) != 0, redraw = 0;

        if (talk_npc >= 0) {
            const NpcDef *d = N[talk_npc].d;
            int len = strlen(d->lines[talk_line]);
            if (talk_chars < len) talk_chars++;
            if (kd & KEY_A) {
                if (talk_chars < len) talk_chars = len;
                else if (++talk_line >= 4 || !d->lines[talk_line][0]) talk_npc = -1;
                else talk_chars = 0;
            }
            speed = 0; redraw = 1;
        } else if (prompt_door >= 0) {
            if (kd & KEY_B) prompt_door = -1;
            if (kd & KEY_A) {
                const Bldg *b = &dd->b[prompt_door];
                float dx, dz; door_pos(b, &dx, &dz);
                if (b->kind == K_MATCH && world_story) { prompt_door = -1; break; }
                bgm_stop();
                if (b->kind == K_MATCH) {
                    static const int OPP[11] = { C_VIPER, C_DANNY, C_JOE, C_STEVE, C_AUSTIN, C_REBECCA, C_MICHELLE, C_SQUID, C_MONTE, C_THIEF, C_VANE };
                    int o = pick_cast(sub, "TONIGHT'S OPPONENT", OPP, 11, NULL);
                    glClearColor(4, 4, 8, 31);
                    if (o >= 0 && o != player) {
                        int win = match_run(sub, player, o);
                        int grade = match_grade();
                        int pay = (win ? 250 : 75) + grade * 2;    /* the purse and the critic's bonus */
                        money += pay; show_wins += win;
                        sprintf(show_msg, win ? "YOU WON  $%d" : "PAID  $%d", pay);
                        sprintf(show_sub, "GRADE %c", match_grade_letter());
                        show_msg_t = 200;
                        if (show_wins >= 3 && !has_belt) {
                            has_belt = 1; strcpy(show_msg, "THE ICW BELT IS YOURS"); show_msg_t = 260; sfx(SFX_CROWD);
                        }
                        game_save();
                    }
                }
                else if (b->kind == K_HOLO) { world_tex_free(-1); interior_run(sub, player); build_district(); }
                else if (b->kind == K_JOE) house_run(sub, player);
                else room_run(sub, player, b->arg);
                glClearColor(dd->sky[0], dd->sky[1], dd->sky[2], 31);
                bgm_start(dd->bgm);
                px = dx; pz = dz + (b->face == 0 ? 0.6f : -0.6f); pyaw = b->face == 0 ? 0 : 180;
                prompt_door = -1;
            }
            speed = 0; redraw = 1;
        } else if (prompt_exit >= 0) {
            const Exit *e = &dd->e[prompt_exit];
            if (kd & KEY_B) prompt_exit = -1;
            else if ((kd & KEY_A) && e->need && !unlocks[e->need - 1]) { sfx(SFX_BELL); redraw = 1; }   // locked gate: no trip
            else if ((kd & KEY_A) && e->to != 255) {
                cur = e->to; dd = &DIST[cur]; px = e->ax; pz = e->az; camyaw = pyaw;
                build_district(); phone_static(); prompt_exit = -1;
                in_car = 0; car_park();
            } else if (kd & KEY_A) { sfx(SFX_BELL); prompt_exit = -1; }
            speed = 0; redraw = 1;
        } else if (in_car) {
            /* driving: the pad drives the pickup, the camera sits behind the car, the player is in the seat */
            if (kd & KEY_START) { if (pause_menu(player)) quit = 1; redraw = 1; }
            if (kd & KEY_A) {                                   /* step out on the driver's side */
                in_car = 0; car.speed = 0;
                float sx2 = car.x + cosf(car.a / 57.3f) * 1.7f, sz2 = car.z - sinf(car.a / 57.3f) * 1.7f;
                if (!blocked(sx2, sz2)) { px = sx2; pz = sz2; } else { px = car.x; pz = car.z; }
                near_car = 1; redraw = 1;
            } else {
                float gas = (kh & KEY_UP) ? 1.0f : 0.0f, brake = (kh & KEY_DOWN) ? 1.0f : 0.0f;
                float steer = ((kh & KEY_LEFT) ? 1.0f : 0.0f) - ((kh & KEY_RIGHT) ? 1.0f : 0.0f);
                car_step(gas, brake, steer);
                road_travel();                                  /* the end of the road loads its second place */
                px = car.x; pz = car.z; pyaw = car.a;
                near_car = 0; redraw = 1;
            }
        } else {
            if (kd & KEY_START) { if (pause_menu(player)) quit = 1; redraw = 1; }
            /* The pad goes with the wrestler, not with the map: UP is the way you look on screen, DOWN is
             * back toward you, LEFT and RIGHT are your left and right. The pad is turned by the camera
             * heading, so it stays true whatever way the town was entered from. */
            float pu = ((kh & KEY_UP) ? 1.0f : 0.0f) - ((kh & KEY_DOWN) ? 1.0f : 0.0f);
            float pr = ((kh & KEY_RIGHT) ? 1.0f : 0.0f) - ((kh & KEY_LEFT) ? 1.0f : 0.0f);
            float fx0 = sinf(camyaw / 57.3f), fz0 = cosf(camyaw / 57.3f);
            float dx = fx0 * pu - fz0 * pr, dz = fz0 * pu + fx0 * pr;
            speed = 0;
            if (dx || dz) {
                float l = sqrtf(dx * dx + dz * dz), sp = run ? 0.095f : 0.05f;
                float nx = px + dx / l * sp, nz = pz + dz / l * sp;
                if (!blocked(nx, pz)) px = nx;
                if (!blocked(px, nz)) pz = nz;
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
            { float dcx = car.x - px, dcz = car.z - pz; near_car = dcx * dcx + dcz * dcz < 7.0f; }
            if ((kd & KEY_A) && near_car) { in_car = 1; car.speed = 0; near_car = 0; talk_npc = -1; prompt_door = -1; prompt_exit = -1; }
            else if (kd & KEY_A) {
                float fx = sinf(pyaw / 57.3f), fz = cosf(pyaw / 57.3f), best = 2.4f;
                for (int i = 0; i < nn; i++) {
                    float ex = N[i].x - px, ez = N[i].z - pz, d = sqrtf(ex * ex + ez * ez);
                    if (d < best && (ex * fx + ez * fz) > -0.2f) { best = d; talk_npc = i; }
                }
                if (talk_npc >= 0) { talk_line = 0; talk_chars = 0; }
                else if (nd >= 0) prompt_door = nd;
                else if (ne >= 0) prompt_exit = ne;
            } else if (armed && (dx || dz)) {
                if (nd >= 0) { prompt_door = nd; armed = 0; }
                else if (ne >= 0) { prompt_exit = ne; armed = 0; }
            }
        }
        for (int i = 0; i < nn; i++) npc_update(&N[i], i, px, pz);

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
        for (int q = 0; q < 4; q++) {
            glPushMatrix(); glTranslatef(QC[q][0] * SC, 0, QC[q][1] * SC); glCallList(dl_ground[q]); glPopMatrix(1);
        }
        for (int i = 0; i < dd->nb; i++) {
            const Bldg *b = &dd->b[i];
            float bx = (b->x0 + b->x1) * 0.5f, bz = (b->z0 + b->z1) * 0.5f;
            if ((bx - px) * (bx - px) + (bz - pz) * (bz - pz) > 2300.0f) continue;
            glPushMatrix(); glTranslatef(bx * SC, 0, bz * SC); glCallList(dl_bldg[i]); glPopMatrix(1);
        }
        lights_on();
        Pose pp;
        walk_pose_simple(&pp, walk, speed, run);
        car_draw();
        if (!in_car) draw_wrestler(me, px, pz, pyaw, &pp, 2);
        for (int i = 0; i < nn; i++) {
            float ex = N[i].x - ox, ez = N[i].z - oz;
            if (N[i].lk == me || ex * ex + ez * ez > 400.0f) continue;
            Pose np; walk_pose_simple(&np, N[i].walk, N[i].speed, 0);
            wr_lod = 1; draw_wrestler(N[i].lk, N[i].x, N[i].z, N[i].yaw, &np, 3 + i); wr_lod = 0;
        }
        glFlush(0);
        swiWaitForVBlank();
        if (show_msg_t > 0) { show_msg_t--; if (!show_msg_t) redraw = 1; }
        if (redraw || (frame & 7) == 0) phone_draw(px, pz, pyaw);
    }
    bgm_stop();
    world_tex_free(-1);
    glClearColor(4, 4, 8, 31);
}
