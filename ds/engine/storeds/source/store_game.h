/* CONVENIENCE STORE 64 - gameplay layer: dialogue, people, traffic, police, interiors, the chapter engine, HUD, title/pause/ending, main loop.
 * Headings: people and cars use a heading angle a with forward (cos a, sin a); the renderer wants yaw = PI/2 - a (forward = (sin yaw, cos yaw)). */
#include "store_story.h"
#define PI_H 3.14159265f
static float f_rand01(void) { return rndf(); }

/* ================= flags and shared state ================= */
static int view_first, enter_t, enter_car = -1; static float look_off;   /* GTA view: 0 = behind the player, 1 = through the player's eyes */
static int hide_player, title_mode, fl_end, fl_basq, fl_choice, cur_beat, room = -1, room_door = -1, wanted_i, in_car = -1, started, gs_state, card_n, card_t, end_t, pause_t;
static int p_down;                       /* knocked down by a car: frames left on the ground */
static float p_kvx, p_kvz, shake_t;      /* knockback slide speed and the camera shake left after an impact */
enum { GS_TITLE, GS_PLAY, GS_CARD, GS_END };
static float wanted, crime_clock, busted_clock; static int punch_t, caught3, shop_rep, thieves_seen;
static char phone_from[24], phone_msg[120]; static int phone_t;
static int arc_hi[3] = { 0, 0, 0 }; static int mh_day = -1;   /* DS extras: Holo Hits high scores, Moonlight Holler produce last sold day */

/* ================= dialogue ================= */
typedef struct { const char *who; char text[200]; char opt[3][26]; int nopt; } Q;
static Q dq[8]; static int dq_h, dq_n, dsel, dlast = -1, dwait;
static int dialog_active(void) { return dq_n > 0; }
static void say_d(const char *who, const char *text)
{
    if (dq_n >= 8) return; Q *q = &dq[(dq_h + dq_n) % 8]; q->who = who; strncpy(q->text, text, 199); q->text[199] = 0; q->nopt = 0; dq_n++;
}
static void say_choice(const char *who, const char *text, const char *opts)       /* opts: "a|b|c" */
{
    if (dq_n >= 8) return; Q *q = &dq[(dq_h + dq_n) % 8]; q->who = who; strncpy(q->text, text, 199); q->text[199] = 0; q->nopt = 0; dsel = 0;
    char buf[80]; strncpy(buf, opts, 79); buf[79] = 0; char *p = buf; while (q->nopt < 3 && *p) { char *e = strchr(p, '|'); if (e) *e = 0; strncpy(q->opt[q->nopt], p, 25); q->opt[q->nopt][25] = 0; q->nopt++; if (!e) break; p = e + 1; }
    dq_n++;
}
static void phone_text(const char *from, const char *text) { strncpy(phone_from, from, 23); phone_from[23] = 0; strncpy(phone_msg, text, 119); phone_msg[119] = 0; phone_t = 420; h_blip(1500, 1); }
static void dialog_input(unsigned kd, unsigned kh)
{
    (void)kh; if (!dq_n) return; Q *q = &dq[dq_h]; if (dwait > 0) { dwait--; return; }
    if (q->nopt) { if (kd & K_UP) { if (dsel > 0) dsel--; } if (kd & K_DOWN) { if (dsel < q->nopt - 1) dsel++; } if (kd & K_LEFT) { if (dsel > 0) dsel--; } if (kd & K_RIGHT) { if (dsel < q->nopt - 1) dsel++; } }
    if (kd & (K_KICK | K_USE | K_START)) { if (q->nopt) dlast = dsel; dq_h = (dq_h + 1) % 8; dq_n--; dwait = 8; h_blip(900, 0); }
}
static int dialog_result(void) { int r = dlast; dlast = -1; return r; }

/* ================= looks and people ================= */
typedef struct { unsigned char sr, sg, sb, pr, pg, pb, skin, hr, hg, hb, style, extra; } Look;   /* style: 0 short hair, 1 long, 2 bald, 3 cap; extra: 1 beard, 2 glasses, 4 bulky */
static const unsigned char SKIN[4][3] = { { 27, 21, 16 }, { 22, 16, 11 }, { 15, 10, 7 }, { 29, 24, 20 } };
static const unsigned char SHIRTS[10][3] = { { 24, 6, 6 }, { 6, 10, 22 }, { 26, 26, 25 }, { 6, 18, 9 }, { 26, 20, 4 }, { 18, 8, 22 }, { 8, 20, 22 }, { 26, 12, 4 }, { 10, 10, 12 }, { 22, 14, 18 } };
static const unsigned char PANTS[5][3] = { { 5, 6, 10 }, { 4, 4, 5 }, { 13, 10, 7 }, { 9, 10, 12 }, { 7, 12, 8 } };
static const unsigned char HAIRS[5][3] = { { 3, 2, 2 }, { 9, 5, 2 }, { 18, 13, 5 }, { 24, 24, 24 }, { 12, 4, 2 } };
static Look random_look(void)
{
    Look l; int s = rndi(10), p = rndi(5), k = rndi(4), h = rndi(5);
    l.sr = SHIRTS[s][0]; l.sg = SHIRTS[s][1]; l.sb = SHIRTS[s][2]; l.pr = PANTS[p][0]; l.pg = PANTS[p][1]; l.pb = PANTS[p][2]; l.skin = (unsigned char)k;
    l.hr = HAIRS[h][0]; l.hg = HAIRS[h][1]; l.hb = HAIRS[h][2]; l.style = (unsigned char)rndi(4); l.extra = (unsigned char)((rndi(6) == 0 ? 1 : 0) | (rndi(5) == 0 ? 2 : 0)); return l;
}
#define LK(sr, sg, sb, pr, pg, pb, sk, hr, hg, hb, st, ex) { sr, sg, sb, pr, pg, pb, sk, hr, hg, hb, st, ex }
static const Look L_AUSTIN = LK(6, 18, 9, 5, 6, 12, 1, 3, 2, 2, 0, 0), L_COP = LK(5, 8, 20, 3, 4, 9, 0, 3, 2, 2, 3, 0);
typedef struct { const char *name; Look look; } Named;
static const Named NAMED[] = {
    { "MR. SHARMA", LK(24, 20, 10, 8, 8, 9, 1, 24, 24, 24, 0, 2) }, { "PANDIT-JI", LK(28, 15, 3, 28, 14, 3, 1, 24, 24, 24, 2, 1) }, { "DR. VANE", LK(8, 5, 12, 4, 4, 6, 0, 3, 2, 3, 1, 2) },
    { "STEVE", LK(26, 26, 25, 5, 6, 12, 3, 12, 6, 2, 0, 1) }, { "MOM", LK(24, 14, 18, 9, 8, 11, 1, 16, 16, 16, 1, 0) }, { "HARLAN PRICE", LK(7, 7, 8, 5, 5, 6, 3, 18, 18, 18, 0, 0) },
    { "TEO", LK(18, 4, 4, 5, 6, 10, 2, 2, 1, 1, 3, 0) }, { "DANI", LK(26, 8, 10, 6, 8, 14, 0, 10, 4, 2, 1, 0) }, { "BEN", LK(9, 13, 20, 8, 8, 9, 2, 3, 2, 2, 0, 3) },
    { "SAMURAI", LK(7, 9, 20, 8, 9, 12, 3, 14, 6, 3, 0, 5) }, { "GRAVE", LK(5, 5, 6, 4, 4, 6, 3, 4, 4, 5, 3, 0) }, { "THE EXTRA", LK(22, 22, 22, 10, 10, 10, 3, 8, 6, 4, 0, 0) },
    { "RHETT", LK(12, 18, 12, 6, 8, 10, 0, 18, 13, 5, 0, 1) }, { "DR. MARROW", LK(20, 20, 18, 6, 6, 8, 3, 24, 24, 24, 2, 3) }, { "MRS. OKAFOR", LK(18, 8, 14, 8, 6, 8, 2, 20, 20, 20, 1, 0) },
    { "DR. ANAND", LK(26, 26, 26, 8, 8, 10, 1, 3, 2, 2, 0, 2) }, { "REBECCA", LK(26, 12, 12, 7, 10, 18, 0, 20, 13, 4, 1, 0) },
};
static const Look *named_look(const char *n) { for (unsigned i = 0; i < sizeof NAMED / sizeof NAMED[0]; i++) if (!strcmp(NAMED[i].name, n)) return &NAMED[i].look; return 0; }
static u16 flatc(int r, int g, int b, float d) { return shade_col(r, g, b, light_k() * 0.9f + 0.1f, d); }
static void draw_person(float x, float z, float yaw, float walk, float speed, const Look *lk, int down)
{
    float d = dist3(x, 1, z); if (d > 70) return;
    /* level of detail by distance (DS 3D: every box is a draw of its own, so far people drop the small parts) */
    int lod = d < 7.0f ? 2 : d < 16.0f ? 1 : 0;
    float sw = speed > 0.01f ? f_sin(walk) * 0.75f : 0, w = (lk->extra & 4) ? 1.3f : 1.0f; const unsigned char *sk = SKIN[lk->skin & 3];
    if (down) { cuboid(x, 0, z, yaw, 0, 0, 0, 0, 0, 0, 0.18f, 0, 0.3f, 0.18f, 0.85f, lk->sr, lk->sg, lk->sb); return; }
    int pr = lk->pr, pg = lk->pg, pb = lk->pb;
    cuboid(x, 0, z, yaw, 0, 0, 0.9f, 0, sw, -0.12f * w, -0.45f, 0, 0.1f * w, 0.45f, 0.11f * w, pr, pg, pb);
    cuboid(x, 0, z, yaw, 0, 0, 0.9f, 0, -sw, 0.12f * w, -0.45f, 0, 0.1f * w, 0.45f, 0.11f * w, pr, pg, pb);
    if (lod >= 1) {
    cuboid(x, 0, z, yaw, 0, -0.12f * w, 0.9f, 0, sw, 0, -0.88f, 0.04f, 0.11f * w, 0.05f, 0.15f, 3, 3, 3);       /* shoes */
    cuboid(x, 0, z, yaw, 0, 0.12f * w, 0.9f, 0, -sw, 0, -0.88f, 0.04f, 0.11f * w, 0.05f, 0.15f, 3, 3, 3);
    }
    cuboid(x, 0, z, yaw, 0, 0, 0, 0, 0, 0, 1.2f, 0, 0.26f * w, 0.32f, 0.14f * w, lk->sr, lk->sg, lk->sb);
    if (lod >= 1) {
    cuboid(x, 0, z, yaw, 0, 0.35f * w, 1.45f, 0, -sw, 0, -0.28f, 0, 0.07f * w, 0.3f, 0.08f * w, lk->sr, lk->sg, lk->sb);
    cuboid(x, 0, z, yaw, 0, -0.35f * w, 1.45f, 0, sw, 0, -0.28f, 0, 0.07f * w, 0.3f, 0.08f * w, lk->sr, lk->sg, lk->sb);
    }
    if (lod >= 2) {
    cuboid(x, 0, z, yaw, 0, 0.35f * w, 1.45f, 0, -sw, 0, -0.6f, 0, 0.065f * w, 0.07f, 0.075f * w, sk[0], sk[1], sk[2]);      /* hands */
    cuboid(x, 0, z, yaw, 0, -0.35f * w, 1.45f, 0, sw, 0, -0.6f, 0, 0.065f * w, 0.07f, 0.075f * w, sk[0], sk[1], sk[2]);
    cuboid(x, 0, z, yaw, 0, 0, 1.58f, 0, 0, 0, 0.17f, 0, 0.07f, 0.06f, 0.07f, sk[0] * 9 / 10, sk[1] * 9 / 10, sk[2] * 9 / 10);   /* neck */
    }
    cuboid(x, 0, z, yaw, 0, 0, 1.58f, 0, 0, 0, 0.42f, 0, 0.15f, 0.16f, 0.14f, sk[0], sk[1], sk[2]);                                /* head */
    if (lk->style != 2) cuboid(x, 0, z, yaw, 0, 0, 1.58f, 0, 0, 0, 0.62f, -0.01f, 0.165f, lk->style == 3 ? 0.05f : 0.06f, 0.15f, lk->hr, lk->hg, lk->hb);   /* hair top / cap */
    if (lod >= 2) {
    if (lk->style == 1) cuboid(x, 0, z, yaw, 0, 0, 1.58f, 0, 0, 0, 0.45f, -0.12f, 0.165f, 0.2f, 0.05f, lk->hr, lk->hg, lk->hb);          /* long hair */
    if (lk->style == 3) cuboid(x, 0, z, yaw, 0, 0, 1.58f, 0, 0, 0, 0.58f, 0.2f, 0.14f, 0.025f, 0.09f, lk->hr, lk->hg, lk->hb);            /* cap brim */
    cuboid(x, 0, z, yaw, 0, -0.065f, 1.58f, 0, 0, 0, 0.45f, 0.145f, 0.025f, 0.03f, 0.01f, 2, 2, 3); cuboid(x, 0, z, yaw, 0, 0.065f, 1.58f, 0, 0, 0, 0.45f, 0.145f, 0.025f, 0.03f, 0.01f, 2, 2, 3);   /* eyes */
    if (lk->extra & 1) cuboid(x, 0, z, yaw, 0, 0, 1.58f, 0, 0, 0, 0.3f, 0.1f, 0.14f, 0.07f, 0.06f, lk->hr, lk->hg, lk->hb);                     /* beard */
    if (lk->extra & 2) cuboid(x, 0, z, yaw, 0, 0, 1.58f, 0, 0, 0, 0.46f, 0.155f, 0.14f, 0.025f, 0.01f, 2, 2, 4);                                /* glasses */
    }
}
static void shadow_at(float x, float z, float rx, float rz, float yaw)
{
    float d = dist3(x, 0, z); if (d > 30) return; float s = f_sin(yaw), c = f_cos(yaw); u16 col = shade_col(2, 3, 2, light_k() * 0.5f, d);
    V3 p[4]; float ex[4] = { -rx, rx, rx, -rx }, ez[4] = { -rz, -rz, rz, rz };
    for (int i = 0; i < 4; i++) p[i] = v3(x + ex[i] * c + ez[i] * s, 0.02f, z - ex[i] * s + ez[i] * c); g_noz = 1; poly3(p, 4, col); g_noz = 0;
}

/* ================= peds, cars, police ================= */
typedef struct { float x, z, a, speed, anim, kvx, kvz; Look look; int kind, timer, down, flee, active, talk, pers, hp, fight, cower; float atk_t; } Ped;       /* kind 0 pedestrian, 1 cop; kvx/kvz = slide after a car hit; pers = personality; fight/cower = reaction timers */
typedef struct { float x, z, a, speed, hop; int color, driver, active, parked, cop, dir, stuck, locked, kindc, dmg; } Car;     /* driver -1 none 0 player 1 npc; kindc 0 sedan 1 pickup */
/* ---- personalities: every unnamed pedestrian gets one. It picks their small talk and how they take a punch. ---- */
enum { PE_COWARD, PE_HOTHEAD, PE_WEIRDO, PE_JOKER, PE_KIND, PE_LOUD, PE_N };
typedef struct { const char *who; const char *talk[5]; const char *hit[3]; const char *fight[3]; const char *cower[2]; int fight_pct, cower_pct; } Pers;
static const Pers PERS[PE_N] = {
    { "NERVE-RACKED GUY",
      { "Please don't talk to me.", "Is someone following you? I mean me.", "I only came out for milk.", "If I stand very still, it can't see me.", "My therapist says I'm doing great." },
      { "Okay! Take my wallet!", "Not the face, please!", "I have a family!" },
      { "I'm... I'm calling my mother!", "Don't! I bruise like a peach!" },
      { "I'm calling my mother!", "Don't hurt me, don't hurt me." }, 0, 100 },
    { "HOTHEAD",
      { "What!", "You looking at me?", "Say it to my face.", "This town is full of clowns.", "Mind your business, chief." },
      { "You just made a big mistake.", "Oh, you wanna go?", "I've waited all day for this." },
      { "Come on then!", "I'll fold you, buddy.", "Put 'em up, store boy." },
      { "Fine. FINE.", "I'm not scared of you." }, 100, 0 },
    { "STRANGE MAN",
      { "The pigeons know your name.", "I met a man made of weather.", "Do you ever hear a phone that isn't there?", "I sold my shadow. Good price.", "There's a door in the lake." },
      { "You've disturbed the arrangement.", "The moon saw that.", "It doesn't hurt. It echoes." },
      { "The lake sends its regards.", "I will fold you into a shape." },
      { "The arrangement is off, then.", "I'll go. The birds are watching." }, 50, 20 },
    { "SMARTASS",
      { "Nice shirt. Was it on sale?", "I'm not saying you're slow, but snails wave.", "Hey, it's the Quick Mart guy. Discount?", "You look like a man who eats cereal for dinner.", "I'd shake your hand, but I don't know where it's been." },
      { "Whoa, hands! I'm a local treasure!", "Okay, okay, you're the tough one. Happy?", "I'm telling everyone about this." },
      { "You swing like a man with one arm.", "This is going in the group chat." },
      { "Touché. I'll be over here.", "Fine, I'm leaving. Rude town." }, 35, 40 },
    { "KIND STRANGER",
      { "You look tired, honey. Drink some water.", "My grandson works nights too. You take care.", "Thank you for keeping the store open.", "Here, have a lozenge. Your voice sounds rough.", "You're doing better than you think." },
      { "Oh! Oh dear. Are you alright?", "That's alright. We all have days.", "Please don't. I'm not angry, I'm worried." },
      { "I don't want to do this.", "Stop it. Please." },
      { "I'll go. God bless you.", "I'm sorry. I'm sorry. I'll leave." }, 0, 85 },
    { "LOUDMOUTH",
      { "This town's a toilet and I'm the only one who cleans it.", "Bought a hot dog here. Got a divorce. Not related.", "You know what's bullshit? Parking.", "The hell is that smell? Burnt hair and hope.", "I've had better service in a jail." },
      { "What the hell is wrong with you?!", "You piece of shit!", "Cheap shot from a cheap town." },
      { "Alright, you dickhead. Let's do this.", "I'll knock your teeth into next week." },
      { "Yeah, run. See if I care.", "Not worth my time, pal." }, 70, 10 },
};
#define MAX_PEDS 12
#define MAX_CARS 10
static Ped peds[MAX_PEDS]; static Car cars[MAX_CARS]; static int car_crashes;   /* hard hits taken by the car the player drives */
static const unsigned char CARCOL[8][3] = { { 6, 10, 24 }, { 24, 4, 4 }, { 26, 26, 25 }, { 4, 4, 5 }, { 24, 22, 4 }, { 6, 18, 8 }, { 18, 18, 20 }, { 22, 10, 4 } };
static int lane_dir(int k) { switch (k) { case T_ROAD_HS: return 0; case T_ROAD_HN: return 1; case T_ROAD_VW: return 2; case T_ROAD_VE: return 3; } return -1; }
static const int DXI[4] = { 1, -1, 0, 0 }, DZI[4] = { 0, 0, 1, -1 }, RIGHTI[4] = { 2, 3, 1, 0 }, LEFTI[4] = { 3, 2, 0, 1 };
static float d2(float ax, float az, float bx, float bz) { return (ax - bx) * (ax - bx) + (az - bz) * (az - bz); }
static int drivable(int k) { return k >= 0 && k != T_WATER && k < GROUND_KINDS; }
static int find_cell(int walk, float nx, float nz, float rmin, float rmax, float *ox, float *oz, int *od)
{
    for (int t = 0; t < 40; t++)
    {   float a = rndf() * 6.2832f, r = rmin + rndf() * (rmax - rmin); int cx = (int)floori((nx + f_cos(a) * r) / CS), cy = (int)floori((nz + f_sin(a) * r) / CS);
        if (cx < 0 || cy < 0 || cx >= WORLD_W || cy >= WORLD_H) continue; int k = world_grid[cy][cx];
        if (walk ? (k == T_SIDEWALK) : (lane_dir(k) >= 0)) { *ox = (cx + 0.5f) * CS; *oz = (cy + 0.5f) * CS; if (od) *od = lane_dir(k); return 1; }
    }
    return 0;
}
static void spawn_ped(Ped *p, int kind)
{
    float x, z; if (!find_cell(1, p_x, p_z, kind ? 30 : 22, kind ? 45 : 60, &x, &z, 0)) return;
    memset(p, 0, sizeof *p); p->x = x + (rndf() - 0.5f) * 3; p->z = z + (rndf() - 0.5f) * 3; p->a = rndf() * 6.2832f; p->kind = kind; p->look = kind ? L_COP : random_look(); p->active = 1; p->talk = rndi(1000);
    p->pers = kind ? PE_HOTHEAD : rndi(PE_N); p->hp = 2 + (p->pers == PE_HOTHEAD || p->pers == PE_LOUD);
}
static void spawn_car(Car *c, int cop)
{
    float x, z; int d; if (!find_cell(0, p_x, p_z, cop ? 40 : 40, cop ? 70 : 90, &x, &z, &d)) return;
    for (int i = 0; i < MAX_CARS; i++) if (cars[i].active && d2(cars[i].x, cars[i].z, x, z) < 100) return;
    memset(c, 0, sizeof *c); c->x = x; c->z = z; c->dir = d; c->a = f_atan2((float)DZI[d], (float)DXI[d]); c->speed = 8; c->color = cop ? 2 : rndi(8); c->driver = 1; c->active = 1; c->cop = cop; c->kindc = rndi(4) == 0;
}
static void crime(float stars) { if (wanted < stars) wanted = stars; else wanted += 0.5f; if (wanted > 5) wanted = 5; crime_clock = 0; }
static void clear_wanted(void) { wanted = 0; for (int i = 0; i < MAX_PEDS; i++) if (peds[i].kind == 1) peds[i].active = 0; for (int i = 0; i < MAX_CARS; i++) if (cars[i].cop && i != in_car) cars[i].active = 0; }
static void place_player(float x, float z, float yaw) { p_x = x; p_z = z; p_yaw = yaw; cam_yaw = yaw; p_speed = 0; p_down = 0; p_kvx = p_kvz = 0; }

static void car_draw(const Car *c)
{
    float d = dist3(c->x, 1, c->z); if (d > 90) return; float yaw = PI_H / 2 - c->a, night = night_amt();
    int r = CARCOL[c->color][0], g = CARCOL[c->color][1], b = CARCOL[c->color][2]; if (c->cop) { r = 3; g = 3; b = 4; }
    shadow_at(c->x, c->z, 1.0f, 2.0f, yaw);
    #define CP(lx, ly, lz, hx, hy, hz, rr, gg, bb) cuboid(c->x, 0, c->z, yaw, 0, 0, 0, 0, 0, lx, ly, lz, hx, hy, hz, rr, gg, bb)
    CP(0, 0.6f, 0, 0.92f, 0.32f, 2.1f, r, g, b);
    if (c->cop) CP(0, 0.65f, 0, 0.94f, 0.12f, 2.12f, 26, 26, 26);
    if (c->kindc && !c->cop) { CP(0, 1.1f, 0.9f, 0.84f, 0.3f, 0.7f, r, g, b); CP(0, 0.95f, -0.9f, 0.86f, 0.1f, 0.95f, r * 3 / 4, g * 3 / 4, b * 3 / 4); }
    else { CP(0, 1.12f, -0.2f, 0.8f, 0.3f, 1.05f, r, g, b); if (d < 24) { CP(0, 1.14f, 0.82f, 0.74f, 0.2f, 0.02f, 4, 6, 9); CP(0, 1.14f, -1.24f, 0.74f, 0.2f, 0.02f, 4, 6, 9); CP(0.81f, 1.14f, -0.2f, 0.02f, 0.2f, 0.85f, 4, 6, 9); CP(-0.81f, 1.14f, -0.2f, 0.02f, 0.2f, 0.85f, 4, 6, 9); } }
    if (d < 16) { CP(0.95f, 0.26f, 1.35f, 0.07f, 0.26f, 0.3f, 2, 2, 2); CP(-0.95f, 0.26f, 1.35f, 0.07f, 0.26f, 0.3f, 2, 2, 2); CP(0.95f, 0.26f, -1.35f, 0.07f, 0.26f, 0.3f, 2, 2, 2); CP(-0.95f, 0.26f, -1.35f, 0.07f, 0.26f, 0.3f, 2, 2, 2); }
    int lit = night > 0.3f; if (d < 22) { CP(0.62f, 0.7f, 2.12f, 0.2f, 0.08f, 0.03f, lit ? 31 : 26, lit ? 30 : 26, lit ? 20 : 18); CP(-0.62f, 0.7f, 2.12f, 0.2f, 0.08f, 0.03f, lit ? 31 : 26, lit ? 30 : 26, lit ? 20 : 18); }
    if (d < 22) { CP(0.62f, 0.7f, -2.12f, 0.2f, 0.08f, 0.03f, 24, 2, 2); CP(-0.62f, 0.7f, -2.12f, 0.2f, 0.08f, 0.03f, 24, 2, 2); }
    if (c->cop) { int ph = (frames >> 3) & 1; CP(-0.35f, 1.5f, 0, 0.3f, 0.07f, 0.12f, ph ? 31 : 6, 2, ph ? 3 : 4); CP(0.35f, 1.5f, 0, 0.3f, 0.07f, 0.12f, ph ? 6 : 6, 3, ph ? 4 : 31); }
    #undef CP
}
/* ================= crashes: cars, people and the player ================= */
/* A car is two discs, one at the front bumper and one at the rear. That is cheap and it stops long cars passing through
 * each other nose first, which a single circle does not. */
#define CAR_DISC_OFF 1.15f
#define CAR_DISC_R 1.05f
static int car_disc_hit(const Car *a, const Car *b, float *out_nx, float *out_nz, float *out_depth)
{
    static const float OFF[2] = { -CAR_DISC_OFF, CAR_DISC_OFF }; float ca[2], sa[2], cb[2], sb[2]; float best = 0;
    ca[0] = f_cos(a->a); sa[0] = f_sin(a->a); cb[0] = f_cos(b->a); sb[0] = f_sin(b->a); ca[1] = ca[0]; sa[1] = sa[0]; cb[1] = cb[0]; sb[1] = sb[0];
    for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++)
    {   float ax = a->x + ca[i] * OFF[i], az = a->z + sa[i] * OFF[i], bx = b->x + cb[j] * OFF[j], bz = b->z + sb[j] * OFF[j];
        float dx = bx - ax, dz = bz - az, d = f_sqrt(dx * dx + dz * dz), rr = CAR_DISC_R * 2;
        if (d < rr && rr - d > best) { best = rr - d; if (d < 0.01f) { dx = cb[0]; dz = sb[0]; d = 1.0f; } *out_nx = dx / d; *out_nz = dz / d; } }
    *out_depth = best; return best > 0.0f;
}
static void cam_shake(float amt) { if (amt > shake_t) shake_t = amt > 1.0f ? 1.0f : amt; }
/* a car meets a pedestrian: the body is thrown along the road and slides, then gets up */
static void ped_knocked(Ped *q, float from_x, float from_z, float vx, float vz)
{
    if (!q->active || q->down) return;
    q->down = 1; q->timer = 150 + rndi(120); q->speed = 0; q->flee = 0;
    float dx = q->x - from_x, dz = q->z - from_z, d = f_sqrt(dx * dx + dz * dz) + 0.01f;
    q->kvx = vx + dx / d * 2.2f; q->kvz = vz + dz / d * 2.2f;
    if (!dialog_active() && rndf() < 0.5f) say_d(PERS[q->pers].who, PERS[q->pers].hit[rndi(3)]);
}
/* the player punched this pedestrian: fight back, cower, or go down. Their personality decides, and they say why. */
static void ped_attacked(Ped *q)
{
    if (!q->active) return;
    const Pers *pe = &PERS[q->pers];
    if (q->kind == 1) { crime(2); q->down = 1; q->timer = 200; q->speed = 0; if (!dialog_active()) say_d("OFFICER", "ASSAULTING AN OFFICER. BAD IDEA."); h_blip(260, 1); return; }
    crime(1); q->hp--;
    if (q->hp > 0 && rndi(100) < pe->fight_pct)
    {   q->fight = 300 + rndi(240); q->cower = 0; q->speed = 0; q->atk_t = 0.8f; q->a = f_atan2(p_z - q->z, p_x - q->x);
        if (!dialog_active()) say_d(pe->who, pe->fight[rndi(3)]); h_blip(220, 1); return; }
    if (q->hp > 0 && rndi(100) < pe->cower_pct)
    {   q->cower = 90 + rndi(60); q->fight = 0; q->speed = 0;
        if (!dialog_active()) say_d(pe->who, pe->cower[rndi(2)]); h_blip(180, 1); return; }
    q->down = 1; q->timer = 240; q->speed = 0; q->fight = 0; q->cower = 0; q->hp = 2;
    if (!dialog_active()) say_d(pe->who, pe->hit[rndi(3)]); h_blip(260, 1);
    for (int j = 0; j < MAX_PEDS; j++) if (peds[j].active && peds[j].kind == 0 && d2(peds[j].x, peds[j].z, q->x, q->z) < 420) peds[j].flee = 300;
}
static void car_hits_ped(Car *c)
{
    if (f_abs(c->speed) < 2.0f) return; float fx_ = f_cos(c->a), fz_ = f_sin(c->a);
    for (int i = 0; i < MAX_PEDS; i++)
    {   Ped *q = &peds[i]; if (!q->active || q->down) continue;
        float dx = q->x - c->x, dz = q->z - c->z, along = dx * fx_ + dz * fz_, side = f_abs(-dx * fz_ + dz * fx_);
        if (f_abs(along) > 2.5f || side > 1.4f) continue;
        ped_knocked(q, c->x, c->z, fx_ * c->speed * 0.55f, fz_ * c->speed * 0.55f);
        fx_crash(c->x + fx_ * 2.3f, 0.75f, c->z + fz_ * 2.3f, 5);
        h_blip(140, 1); c->speed *= 0.72f; c->hop = 0.14f;
        if (in_car >= 0 && c == &cars[in_car]) { crime(q->kind == 1 ? 3 : 2); cam_shake(0.5f); }
    }
}
/* two car bodies touch: push them apart, bounce them, hurt both, throw a crash burst */
static void car_crash(Car *a, Car *b, float nx, float nz, float depth)
{
    float push = depth * 0.5f + 0.04f;
    if (!blocked(a->x - nx * push, a->z - nz * push, 1.1f)) { a->x -= nx * push; a->z -= nz * push; }
    if (!blocked(b->x + nx * push, b->z + nz * push, 1.1f)) { b->x += nx * push; b->z += nz * push; }
    int pa = in_car >= 0 && a == &cars[in_car], pb = in_car >= 0 && b == &cars[in_car];
    float rel = f_abs(a->speed) > f_abs(b->speed) ? f_abs(a->speed) : f_abs(b->speed);
    float va = a->speed, vb = b->speed;
    if (pa) a->speed = -va * 0.30f; else if (a->driver == 1) { a->speed = 0; a->stuck += 30; a->a += (va >= 0 ? 0.10f : -0.10f); }
    if (pb) b->speed = -vb * 0.30f; else if (b->driver == 1) { b->speed = 0; b->stuck += 30; b->a += (vb >= 0 ? -0.10f : 0.10f); }
    a->hop = 0.22f; b->hop = 0.18f;
    int dmg = (int)(rel * 1.1f) + 3; if (dmg > 24) dmg = 24;
    a->dmg += dmg; if (a->dmg > 66) a->dmg = 66; b->dmg += dmg; if (b->dmg > 66) b->dmg = 66;
    float mx = (a->x + b->x) * 0.5f, mz = (a->z + b->z) * 0.5f;
    fx_crash(mx, 0.85f, mz, 6 + dmg);
    h_blip(110, 1);
    if (pa || pb) { cam_shake(0.45f + dmg * 0.02f); car_crashes++; if (rel > 10) { health -= (int)(rel * 0.5f); if (health < 1) health = 1; } }
}
static int car_blocked(Car *c, float nx, float nz)
{
    Car t = *c; t.x = nx; t.z = nz;
    for (int i = 0; i < MAX_CARS; i++)
    {   Car *o = &cars[i]; if (o == c || !o->active) continue; float onx, onz, odep;
        if (car_disc_hit(&t, o, &onx, &onz, &odep)) { car_crash(c, o, onx, onz, odep); return 1; } }
    return 0;
}
/* the traffic car reaches the player on foot: damage, knockback and a fall (never a pass-through) */
static int player_hit_check(Car *c)
{
    if (in_car >= 0 || p_down > 0) return 0; float sp = f_abs(c->speed); if (sp < 2.5f) return 0;
    float ca = f_cos(c->a), sa = f_sin(c->a), dx = p_x - c->x, dz = p_z - c->z, along = dx * ca + dz * sa, side = -dx * sa + dz * ca;
    if (f_abs(along) > 2.4f + P_R || f_abs(side) > 1.05f + P_R) return 0;
    /* the shove goes along the road and away from the body */
    float kx = ca * c->speed * 0.55f + dx * 1.5f, kz = sa * c->speed * 0.55f + dz * 1.5f;
    if (sp < 4.0f)
    {   /* a slow nudge: step the player out of the bumper, do not knock them down */
        float hl = 2.4f + P_R, hw = 1.05f + P_R, na = along, ns = side;
        if (hl - f_abs(along) < hw - f_abs(side)) na = along < 0 ? -hl : hl; else ns = side < 0 ? -hw : hw;
        float nx = c->x + na * ca - ns * sa, nz = c->z + na * sa + ns * ca;
        if (!blocked(nx, nz, P_R)) { p_x = nx; p_z = nz; }
        p_kvx = kx * 0.25f; p_kvz = kz * 0.25f;
        if (sp > 1.5f) { health -= 3; if (health < 1) health = 1; }
        c->speed *= 0.5f; cam_shake(0.25f); return 1;
    }
    p_kvx = kx; p_kvz = kz;
    p_down = 40 + (int)(sp * 1.6f); if (p_down > 100) p_down = 100;
    health -= (int)(sp * 1.2f) + 4; if (health < 0) health = 0;
    p_speed = 0; c->speed *= 0.35f; c->hop = 0.2f;
    fx_crash(p_x, 0.8f, p_z, 6); cam_shake(0.9f); h_blip(120, 1);
    return 1;
}
static void car_physics(Car *c, float gas, float brake, float steer, int hand)
{
    const float dt = 1.0f / 60.0f; if (gas > 0) c->speed += (c->speed < 0 ? 22 : 11) * gas * dt; if (brake > 0) c->speed -= (c->speed > 0 ? 24 : 8) * brake * dt;
    if (gas == 0 && brake == 0) c->speed -= c->speed * 0.8f * dt; if (hand) c->speed -= c->speed * 2.2f * dt;
    float top = (c->cop ? 26 : 30) * (1.0f - c->dmg / 200.0f); if (c->speed > top) c->speed = top; if (c->speed < -8) c->speed = -8;
    float grip = f_min(1.0f, f_abs(c->speed) / 6.0f) * (c->speed < 0 ? -1 : 1); c->a += steer * 1.9f * grip * dt * (hand ? 1.7f : 1.0f);
    float nx = c->x + f_cos(c->a) * c->speed * dt, nz = c->z + f_sin(c->a) * c->speed * dt;
    int hit = blocked(nx, nz, 1.3f), other_hit = 0;
    for (int i = 0; i < MAX_CARS && !other_hit; i++)
    {   Car *o = &cars[i]; if (o == c || !o->active) continue; Car t = *c; t.x = nx; t.z = nz; float onx, onz, odep;
        if (car_disc_hit(&t, o, &onx, &onz, &odep)) { other_hit = 1; hit = 1; car_crash(c, o, onx, onz, odep); } }
    if (hit && !other_hit && in_car >= 0 && c == &cars[in_car] && f_abs(c->speed) > 9)
    {   /* a hard hit on a wall: the driver is hurt, the car loses top speed (up to a third) until a new car is taken */
        float hv = f_abs(c->speed) - 9, bx = nx - f_cos(c->a) * 1.2f, bz = nz - f_sin(c->a) * 1.2f;
        health -= (int)(hv * 0.9f + 2); c->dmg += (int)(hv * 1.5f + 4); if (c->dmg > 66) c->dmg = 66; car_crashes++; h_blip(120, 1);
        if (health < 1) health = 1;   /* a crash alone never wastes you: the cops and the street do that */
        fx_crash(bx, 0.8f, bz, 6 + (int)hv); cam_shake(0.55f + hv * 0.03f); c->hop = 0.22f;
    }
    if (hit && !other_hit) { c->speed = -c->speed * 0.3f; c->stuck++; }
    else if (!hit) { c->x = nx; c->z = nz; c->stuck = 0; }
}
static void traffic_update(Car *c)
{
    const float dt = 1.0f / 60.0f;
    if (c->hop > 0.001f) c->hop *= 0.90f; else c->hop = 0;
    if (c->cop)
    {   float want = f_atan2(p_z - c->z, p_x - c->x), df = f_wrap(want - c->a); float steer = df > 0.1f ? 1 : df < -0.1f ? -1 : df * 10; float dd = d2(p_x, p_z, c->x, c->z);
        car_physics(c, dd > 64 ? 1 : 0, dd < 36 ? 1 : 0, steer, 0); if (c->stuck > 20) { c->speed = -6; c->a += 0.8f; c->stuck = 0; } return; }
    if (c->parked || c->driver != 1) { c->speed *= 0.95f; return; }
    int cx = (int)floori(c->x / CS), cy = (int)floori(c->z / CS); float ccx = (cx + 0.5f) * CS, ccz = (cy + 0.5f) * CS; int k = kind_at(c->x, c->z), ld = lane_dir(k);
    if (ld >= 0 && ld != c->dir && (ld == RIGHTI[c->dir] || ld == LEFTI[c->dir] || ld == c->dir)) { if (d2(c->x, c->z, ccx, ccz) < 1.5f) c->dir = ld; }
    if ((k == T_ROAD_X || k == T_CROSS_H || k == T_CROSS_V) && d2(c->x, c->z, ccx, ccz) < 1.0f && c->stuck != -cx * 64 - cy)
    {   c->stuck = -cx * 64 - cy; int r = RIGHTI[c->dir]; int ahead = cell_kind(cx + DXI[c->dir], cy + DZI[c->dir]), side = cell_kind(cx + DXI[r], cy + DZI[r]);
        int can_straight = drivable(ahead) && ahead != T_SIDEWALK && ahead != T_GRASS && ahead != T_GRASS2, can_right = lane_dir(side) == r;
        if (can_right && (!can_straight || rndf() < 0.3f)) c->dir = r;
        else if (!can_straight) { int l = LEFTI[c->dir], ls = cell_kind(cx + DXI[l], cy + DZI[l]); if (lane_dir(ls) == l || ls == T_ROAD_X) c->dir = l; else c->dir = RIGHTI[RIGHTI[c->dir]]; }
        c->x = ccx; c->z = ccz;
    }
    if (DXI[c->dir]) c->z += (ccz - c->z) * 0.1f; else c->x += (ccx - c->x) * 0.1f;
    c->a = f_atan2((float)DZI[c->dir], (float)DXI[c->dir]);
    float want = 10, fdx = (float)DXI[c->dir], fdz = (float)DZI[c->dir];
    for (int i = 0; i < MAX_CARS; i++) { Car *o = &cars[i]; if (o == c || !o->active) continue; float dx = o->x - c->x, dz = o->z - c->z, along = dx * fdx + dz * fdz, across = f_abs(dx * fdz - dz * fdx); if (along > 0 && along < 9 && across < 2.5f) want = 0; }
    { float dx = p_x - c->x, dz = p_z - c->z, along = dx * fdx + dz * fdz, across = f_abs(dx * fdz - dz * fdx); if (along > 0 && along < 7 && across < 2.2f) want = 0; }
    c->speed += (want - c->speed) * 2.0f * dt;
    float nx = c->x + fdx * c->speed * dt, nz = c->z + fdz * c->speed * dt; int nk = kind_at(nx, nz);
    if (!drivable(nk) || nk == T_SIDEWALK || nk == T_GRASS || nk == T_GRASS2) { c->dir = RIGHTI[RIGHTI[c->dir]]; c->speed = 0; return; }
    car_hits_ped(c);
    if (car_blocked(c, nx, nz)) { c->speed *= 0.3f; return; }
    c->x = nx; c->z = nz;
    player_hit_check(c);
}
static void move_slide(float *x, float *z, float dx, float dz, float r) { if (!blocked(*x + dx, *z, r)) *x += dx; if (!blocked(*x, *z + dz, r)) *z += dz; }
static void ped_update(Ped *p)
{
    const float dt = 1.0f / 60.0f;
    if (p->down)
    {   float dt = 1.0f / 60.0f;
        move_slide(&p->x, &p->z, p->kvx * dt, p->kvz * dt, 0.4f); p->kvx *= 0.90f; p->kvz *= 0.90f;
        if (--p->timer <= 0) { p->down = 0; p->flee = 300; p->kvx = p->kvz = 0; } return; }
    if (p->fight > 0)
    {   /* a fighter walks you down and swings; they give up if you get far away */
        float dx = p_x - p->x, dz = p_z - p->z, dd = f_sqrt(dx * dx + dz * dz); p->fight--;
        if (dd > 14.0f) { p->fight = 0; p->flee = 120; return; }
        p->a = f_atan2(dz, dx);
        if (dd > 1.3f) { p->speed = 3.4f; move_slide(&p->x, &p->z, dx / dd * p->speed * dt, dz / dd * p->speed * dt, 0.4f); p->anim += p->speed * dt * 3.2f; }
        else
        {   p->speed = 0; if (p->atk_t > 0) p->atk_t -= dt;
            else { p->atk_t = 1.1f; health -= 3 + rndi(3); if (health < 0) health = 0; h_blip(200, 1); cam_shake(0.2f); fx_sparks(p_x, 1.2f, p_z, 3);
                if (rndi(4) == 0) say_d(PERS[p->pers].who, PERS[p->pers].fight[rndi(3)]); } }
        return; }
    if (p->cower > 0) { p->cower--; p->speed = 0; if (p->cower == 0) p->flee = 240; return; }
    float sp = 1.4f, tx, tz;
    if (p->kind == 1) { tx = p_x; tz = p_z; sp = 4.2f + wanted * 0.35f; if (d2(tx, tz, p->x, p->z) < 1.7f) { sp = 0; busted_clock += dt; } }
    else if (p->flee > 0) { p->flee--; tx = p->x + (p->x - p_x); tz = p->z + (p->z - p_z); sp = 4.0f; }
    else { tx = p->x + f_cos(p->a) * 4; tz = p->z + f_sin(p->a) * 4; int k = kind_at(tx, tz); if (!(k == T_SIDEWALK || k == T_CROSS_H || k == T_CROSS_V || k == T_PARKING) || rndf() < 0.004f) { p->a += (rndf() < 0.5f ? 1 : -1) * PI_H / 2; return; }
        /* small talk in the street: rare, and only close enough to hear */
        if (rndf() < 0.00018f && !dialog_active() && d2(p->x, p->z, p_x, p_z) < 225.0f) say_d(PERS[p->pers].who, PERS[p->pers].talk[rndi(5)]); }
    float a = f_atan2(tz - p->z, tx - p->x); p->a = a; p->speed = sp; float ox = p->x, oz = p->z;
    move_slide(&p->x, &p->z, f_cos(a) * sp * dt, f_sin(a) * sp * dt, 0.4f); if (p->x == ox && p->z == oz && sp > 0) p->a += PI_H / 2; p->anim += sp * dt * 3.2f;
}

/* ================= interiors ================= */
#define ROOM_W 14.0f
#define ROOM_D 10.0f
enum { R_LOFT = 300, R_HOTEL, R_SET };
typedef struct { float x, z, tx, tz, anim, yaw; int state, wait, thief; Look look; } Cust;
static Cust custs[3]; static float ix, iz, iyaw, ianim, ispeed; static int ring_cust = -1, pending, itotal, ipaid;
static const char *room_owner(int r) { switch (r) { case 2: return "MR. SHARMA"; case 3: return "PANDIT-JI"; case 8: return "DR. VANE"; case 5: return "DR. ANAND"; case 226: return "MOM"; case 206: return "MRS. OKAFOR"; case 10: return "TEO"; case 9: return "HARLAN PRICE"; case 11: return "GRAVE"; case R_LOFT: return "RHETT"; case R_HOTEL: return "BEN"; case R_SET: return "DR. VANE"; } return 0; }
static const char *room_owner2(int r) { return r == R_HOTEL ? "SAMURAI" : r == R_SET ? "DR. MARROW" : (const char *)0; }
static void enter_room(int r, int door)
{
    room = r; room_door = door; ix = ROOM_W / 2; iz = ROOM_D - 1.5f; iyaw = PI_H; memset(custs, 0, sizeof custs); ring_cust = -1; dq_n = 0;
}
static void leave_room(void)
{
    int d = room_door; room = -1;
    if (d >= 0) { place_player((doors[d].x + 0.5f) * CS, (doors[d].y + 1.9f) * CS, PI_H); cam_yaw = PI_H; p_yaw = PI_H; }
}
static void cust_spawn(Cust *c)
{
    memset(c, 0, sizeof *c); c->x = ROOM_W / 2; c->z = ROOM_D - 0.8f; c->state = 1; c->tx = 2 + rndf() * 6; c->tz = 2.5f + rndi(3) * 2.2f; c->look = random_look();
    c->thief = rndf() < (cur_beat == 1 ? 0.55f : 0.2f); if (c->thief) { c->look.style = 3; c->look.sr = 3; c->look.sg = 3; c->look.sb = 4; }
}
static int step_to(Cust *c, float sp)
{
    float dx = c->tx - c->x, dz = c->tz - c->z, d = f_sqrt(dx * dx + dz * dz); if (d < 0.2f) return 1; c->x += dx / d * sp / 60.0f; c->z += dz / d * sp / 60.0f; c->yaw = f_atan2(dx, dz); c->anim += sp / 60.0f * 3.2f; return 0;
}
static void store_sim(unsigned kd)
{
    for (int i = 0; i < 3; i++)
    {   Cust *c = &custs[i];
        switch (c->state)
        {   case 0: if (rndi(260) == 0) cust_spawn(c); break;
            case 1: if (step_to(c, 1.6f)) { c->state = 2; c->wait = 90; } break;
            case 2: if (--c->wait <= 0) { if (c->thief) { c->state = 5; c->tx = ROOM_W / 2; c->tz = ROOM_D + 0.5f; } else { c->state = 3; c->tx = 10.5f; c->tz = 6.0f; } } break;
            case 3: if (step_to(c, 1.6f)) c->state = 4; break;
            case 4: break;
            case 5: if (step_to(c, 3.6f)) { c->state = 0; say("A THIEF ESCAPED WITH MOON PIES"); shop_rep--; }
                if ((kd & K_RELOAD) && d2(c->x, c->z, ix, iz) < 4.8f) { c->state = 6; c->wait = 120; caught3++; shop_rep++; h_blip(300, 1); say(caught3 >= 3 && cur_beat == 1 ? "THAT'S THREE" : "GOTCHA. NOT IN MY STORE"); }
                break;
            case 6: if (--c->wait <= 0) { c->state = 7; c->tx = ROOM_W / 2; c->tz = ROOM_D + 0.5f; } break;
            case 7: if (step_to(c, 1.4f)) c->state = 0; break;
        }
    }
    if ((kd & K_KICK) && !dialog_active() && ix > 11.2f && iz > 4 && iz < 8)
        for (int i = 0; i < 3; i++) if (custs[i].state == 4)
        {   ring_cust = i; itotal = 2 + rndi(14); ipaid = itotal < 5 ? 5 : itotal < 10 ? 10 : 20; int ch = ipaid - itotal, right = rndi(3); char t[80], o[80], tmp[8]; strcpy(t, "THAT IS $"); itoa_(itotal, tmp); strcat(t, tmp); strcat(t, ". THEY HAND YOU $"); itoa_(ipaid, tmp); strcat(t, tmp); strcat(t, ". CHANGE?");
            o[0] = 0; for (int k = 0; k < 3; k++) { int v = k == right ? ch : ch + (k < right ? -1 - k : 1 + k); strcat(o, "$"); itoa_(v, tmp); strcat(o, tmp); if (k < 2) strcat(o, "|"); }
            say_choice("REGISTER", t, o); pending = 1; itotal = itotal * 10 + right; break; }
}
static void interior_update(unsigned kd, unsigned kh, int sx, int sy)
{
    if (pending && !dialog_active()) { int r = dialog_result(); if (r >= 0) { if (pending == 1 && ring_cust >= 0) { if (r == itotal % 10) { cash += itotal / 10; shop_rep++; say("THANKS. HAVE A GOOD ONE"); h_blip(1400, 0); } else { shop_rep--; say("THAT'S NOT RIGHT... WHATEVER"); } custs[ring_cust].state = 7; custs[ring_cust].tx = ROOM_W / 2; custs[ring_cust].tz = ROOM_D + 0.5f; ring_cust = -1; }
            else if (pending == 6 && r == 0 && cash >= 2) { cash -= 2; health = health + 15 > 100 ? 100 : health + 15; say("NACHO CHIPS. HEALTH +15"); }
            else if (pending == 2 && r == 0 && cash >= 3) { cash -= 3; health = 100; say("HOLLER JOLT. HEALTH FULL"); } pending = 0; } }
    if (dialog_active()) return;
    float fx = sx / 100.0f, fy = sy / 100.0f; if (kh & K_LEFT) fx = -1; if (kh & K_RIGHT) fx = 1; if (kh & K_UP) fy = 1; if (kh & K_DOWN) fy = -1;
    float m = f_sqrt(fx * fx + fy * fy);
    if (m > 0.15f)
    {   if (m > 1) { fx /= m; fy /= m; } float sp = ((kh & K_ABIL) ? 6.0f : 3.2f) / 60.0f; float nx = ix + fx * sp, nz = iz - fy * sp; int bl = nx < 0.5f || nx > ROOM_W - 0.5f || nz < 0.8f || nz > ROOM_D - 0.3f;
        if (room == 1) { for (int r = 0; r < 3; r++) if (nx > 1.5f && nx < 8.5f && f_abs(nz - (2.5f + r * 2.2f) + 0.9f) < 0.45f) bl = 1; if (nx > 10.4f && nx < 11.2f && nz > 3.5f && nz < 8.5f) bl = 1; }
        else if (room == 3 || room == 8 || room == 2 || room == 5) { if (nz < 3.2f && nx > 4 && nx < 10) bl = 1; }
        if (!bl) { ix = nx; iz = nz; } iyaw = f_atan2(fx, -fy); ispeed = sp * 60; ianim += sp * 3.2f * 3;
        if (iz > ROOM_D - 0.6f && f_abs(ix - ROOM_W / 2) < 1.4f && fy < 0 && room < 300) { leave_room(); return; }
    }
    else ispeed = 0;
    if (room == 1) {
        if ((kd & K_USE) && ix < 2.0f && iz > 7.2f && mh_day != game_day) { mh_day = game_day; cash += 3; say("MOONLIGHT HOLLER PRODUCE +$3"); h_blip(1500, 0); }
        store_sim(kd);
    }
}
static void flat3(float x0, float y0, float z0, float x1, float y1, float z1, int r, int g, int b) { abox((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, r, g, b); }
#ifdef STORE_DS_GL
#include "st_gl_room.h"
#endif
static void render_room(void)
{
    memset(zb, 0, sizeof zb); int fr = 20, fg = 20, fb = 18, wr = 25, wg = 24, wbl = 22, th = room;
    if (th == 3) { fr = 22; fg = 14; fb = 7; wr = 29; wg = 23; wbl = 15; } if (th == 8 || th == R_SET) { fr = 11; fg = 8; fb = 10; wr = 16; wg = 14; wbl = 16; } if (th == 11) { fr = 5; fg = 4; fb = 9; wr = 8; wg = 6; wbl = 13; }
    if (th >= 200 && th < 300) { fr = 15; fg = 11; fb = 7; wr = 27; wg = 25; wbl = 22; } if (th == R_HOTEL) { fr = 16; fg = 8; fb = 8; wr = 24; wg = 22; wbl = 19; } if (th == R_LOFT) { fr = 12; fg = 12; fb = 14; wr = 17; wg = 17; wbl = 20; }
    if (th == 10) { fr = 10; fg = 10; fb = 11; wr = 18; wg = 18; wbl = 17; } if (th == 9) { fr = 24; fg = 22; fb = 20; wr = 28; wg = 28; wbl = 28; }
#ifndef STORE_DS_GL
    for (int y = 0; y < WH; y++) { u32 c = RGB15(1, 1, 3); c |= c << 16; u32 *row = (u32 *)(wb + y * WW); for (int x = 0; x < WW / 2; x++) row[x] = c; }
#else
    G_AMB = 1.0f; glClearColor(1, 1, 3, 31); gl_polyfmt(31);
#endif
    FOG_R = FOG_G = FOG_B = 2; FOGK = 0.003f; cam_set(ROOM_W / 2, 9.2f, ROOM_D + 8.0f, PI_H, -0.62f);
    /* GL mode has no ceiling slab: the camera looks down into the open-front room (dollhouse cutaway) so the back
     * wall, windows, shelves and cabinets all stay visible; the non-GL path below keeps its painted layout. */
#ifndef STORE_DS_GL
    for (int j = 0; j < (int)ROOM_D; j++) for (int i = 0; i < (int)ROOM_W; i++) { int k = (i + j) & 1; g_noz = 1; quad3(v3((float)i, 0, (float)j), v3((float)i, 0, j + 1.0f), v3(i + 1.0f, 0, j + 1.0f), v3(i + 1.0f, 0, (float)j), RGB15(fr + k, fg + k, fb + k)); g_noz = 0; }
#endif
    quad3(v3(0, 0, 0), v3(ROOM_W, 0, 0), v3(ROOM_W, 4.2f, 0), v3(0, 4.2f, 0), RGB15(wr, wg, wbl)); quad3(v3(0, 0, ROOM_D), v3(0, 0, 0), v3(0, 4.2f, 0), v3(0, 4.2f, ROOM_D), RGB15(wr * 9 / 10, wg * 9 / 10, wbl * 9 / 10)); quad3(v3(ROOM_W, 0, 0), v3(ROOM_W, 0, ROOM_D), v3(ROOM_W, 4.2f, ROOM_D), v3(ROOM_W, 4.2f, 0), RGB15(wr * 9 / 10, wg * 9 / 10, wbl * 9 / 10));
    flat3(0, 3.9f, 0, ROOM_W, 4.2f, 0.1f, wr * 3 / 4, wg * 3 / 4, wbl * 3 / 4); flat3(ROOM_W / 2 - 1.4f, 0, ROOM_D - 0.1f, ROOM_W / 2 + 1.4f, 0.03f, ROOM_D + 0.4f, 24, 5, 5);        /* trim and the exit mat */
#ifdef STORE_DS_GL
    gl_room_furniture(th, fr, fg, fb, wr, wg, wbl);
#else
    for (int w = 0; w < 3; w++) flat3(2 + w * 4.2f, 1.6f, 0.02f, 4 + w * 4.2f, 3.2f, 0.06f, 12, 20, 29);
    if (th == 1) {
        for (int r = 0; r < 3; r++) { float z = 2.5f + r * 2.2f - 0.9f; flat3(1.5f, 0, z - 0.35f, 8.5f, 1.7f, z + 0.35f, 22, 22, 24); for (int k = 0; k < 7; k++) flat3(1.7f + k, 0.4f + (k & 1) * 0.6f, z - 0.42f, 2.5f + k, 0.75f + (k & 1) * 0.6f, z + 0.42f, (k * 37 % 10) * 3 + 4, (k * 53 % 10) * 3 + 4, (k * 71 % 10) * 3 + 4); }
        flat3(10.4f, 0, 3.5f, 11.2f, 1.1f, 8.5f, 16, 10, 6); flat3(10.5f, 1.1f, 5.4f, 11.0f, 1.5f, 6.4f, 5, 5, 6); flat3(12.4f, 0, 0.2f, 13.8f, 2.4f, 2.6f, 22, 27, 30); flat3(0.2f, 0, 8, 1.4f, 1.4f, 9.6f, 8, 26, 10); flat3(0.35f, 1.4f, 8.2f, 1.3f, 1.62f, 9.4f, 20, 26, 6); flat3(0.5f, 1.62f, 8.4f, 1.15f, 1.78f, 9.2f, 28, 12, 4);
        flat3(5, 3.0f, 0.06f, 9, 3.6f, 0.1f, 28, 6, 4);
    } else if (th == 8 || th == R_SET) { flat3(2, 0, 2, 6, 0.6f, 3.2f, 16, 6, 6); flat3(9, 0, 2, 10.5f, 1.0f, 3.5f, 9, 8, 6); flat3(5, 1.5f, 0.06f, 8, 3.2f, 0.1f, 28, 28, 27); flat3(6.2f, 2.1f, 0.1f, 6.8f, 2.6f, 0.14f, 6, 12, 22); if (th == R_SET) { flat3(1, 0, 6, 3, 2.2f, 7, 6, 6, 8); flat3(11, 0, 6, 13, 2.2f, 7, 6, 6, 8); flat3(5.5f, 0, 1.2f, 8.5f, 0.5f, 2.2f, 24, 20, 8); } }
    else if (th == 3) { flat3(5, 0, 0.2f, 9, 0.8f, 1.6f, 28, 18, 6); flat3(6.5f, 0.8f, 0.4f, 7.5f, 2.6f, 1.2f, 29, 23, 9); flat3(3, 0, 6, 4, 0.2f, 8, 24, 8, 6); flat3(10, 0, 6, 11, 0.2f, 8, 24, 8, 6); }
    else if (th == 11) { for (int k = 0; k < 4; k++) flat3(1 + k * 2.5f, 0, 0.2f, 2.6f + k * 2.5f, 2.2f, 1.2f, 6, 6, 10); flat3(8, 0, 5, 12, 0.9f, 7, 12, 8, 5); flat3(1, 0, 5, 3, 0.7f, 8, 10, 5, 12); }
    else if (th == 10) { flat3(1, 0, 1, 5, 0.4f, 3, 6, 6, 7); flat3(9, 0, 1, 12.5f, 1.1f, 2, 14, 12, 4); for (int k = 0; k < 3; k++) flat3(1 + k * 4.2f, 0, 6, 3.5f + k * 4.2f, 0.9f, 8, 24 - k * 6, 4 + k * 2, 3); }
    else if (th == 9) { flat3(2, 0, 2, 5, 0.5f, 3, 12, 8, 5); flat3(9, 0, 3, 12, 0.5f, 4.2f, 12, 8, 5); flat3(1, 0, 6, 2.2f, 2.2f, 7, 6, 20, 8); }
    else if (th == R_HOTEL) { flat3(1, 0, 1, 5, 0.6f, 4, 24, 20, 14); flat3(8, 0, 5, 12, 0.8f, 7, 10, 7, 5); flat3(8, 0.8f, 5.2f, 11.5f, 1.0f, 6.8f, 24, 24, 20); flat3(0.2f, 0.1f, 0.06f, 5.8f, 2.8f, 0.1f, 6, 9, 16); for (int k = 0; k < 6; k++) flat3(0.6f + k * 0.9f, 1.0f + (k & 1) * 0.6f, 0.1f, 0.9f + k * 0.9f, 1.3f + (k & 1) * 0.6f, 0.14f, 28, 6, 6); }
    else if (th == R_LOFT) { flat3(1, 0, 6, 5, 0.6f, 8, 10, 12, 18); flat3(9, 0, 1, 13, 0.9f, 3, 6, 6, 7); flat3(9.5f, 0.9f, 1.2f, 10.5f, 1.3f, 2, 4, 4, 5); flat3(5, 0, 1, 8, 1.4f, 1.6f, 4, 4, 6); }
    else flat3(9, 0, 3, 12.5f, 1.1f, 4, 16, 12, 9);
    if (th >= 200 && th < 300) { flat3(1, 0, 1, 4, 0.7f, 3, 24, 12, 8); flat3(10, 0, 5, 13, 0.5f, 7, 10, 8, 6); }
#endif /* STORE_DS_GL */
    FOGK = 0.0f;
    draw_person(ix, iz, iyaw, ianim, ispeed, &L_AUSTIN, 0);
    const char *o = room_owner(th); const Look *lk;
    if (o && (lk = named_look(o))) draw_person(th == 8 ? 9.7f : th == 3 ? 7.0f : th == R_HOTEL ? 3.0f : th == R_SET ? 7.0f : 10.7f, th == 8 ? 2.6f : th == 3 ? 2.2f : th == R_HOTEL ? 5.5f : th == R_SET ? 4.5f : 3.0f, PI_H, 0, 0, lk, 0);
    o = room_owner2(th); if (o && (lk = named_look(o))) draw_person(10.0f, 3.5f, PI_H, 0, 0, lk, 0);
    for (int i = 0; i < 3; i++) if (custs[i].state) draw_person(custs[i].x, custs[i].z, custs[i].yaw, custs[i].anim, (custs[i].state == 2 || custs[i].state == 4) ? 0 : 1, &custs[i].look, custs[i].state == 6);
#ifndef STORE_DS_GL
    upscale();
#endif
}

/* ================= story engine ================= */
static const SL *sc_cur; static int sc_wait_choice, sc_skip, ending;
static const char *SPOT_NAME[SP_N] = { "VAN", "POLE", "LOFTS", "BUS", "HOTEL", "PARK", "GATE", "SET" };
static const int SPOT_XY[SP_N][2] = { { SPOT_VAN_X, SPOT_VAN_Y }, { SPOT_CAM_POLE_X, SPOT_CAM_POLE_Y + 1 }, { 44, 45 }, { SPOT_BUS_X, SPOT_BUS_Y }, { 48, 45 }, { SPOT_PARK_X + 1, SPOT_PARK_Y }, { SPOT_BASE_GATE_X, SPOT_BASE_GATE_Y - 1 }, { 40, 46 } };
static int door_for_fac(int fac) { for (int i = 0; i < DOOR_N; i++) if (doors[i].fac == fac) return i; return -1; }
static int beat_target(float *x, float *z)
{
    if (cur_beat >= NBEATS) return 0; const Beat *b = &BEATS[cur_beat];
    if (b->kind == BK_DOOR || b->kind == BK_THIEVES) { int d = door_for_fac(b->where); if (d < 0) return 0; *x = (doors[d].x + 0.5f) * CS; *z = (doors[d].y + 1.4f) * CS; return 1; }
    if (b->kind == BK_SPOT || b->kind == BK_DRIVE) { *x = (SPOT_XY[b->where][0] + 0.5f) * CS; *z = (SPOT_XY[b->where][1] + 0.5f) * CS; return 1; }
    return 0;
}
/* ---- save: one record in the cart chip / SD file / RAM mirror, written by SAVE GAME in the pause menu, on a chapter
 * beat and on leaving the arcade; Continue on the title screen loads it (chapter, clock, cash, health, position and
 * room, Moonlight Holler day, the three arcade high scores) ---- */
typedef struct { unsigned magic; short beat, day; short min, cash, health, rep; short mh_day, hi_viper, hi_pill, hi_dream;
                 short px16, pz16, yaw100, room, room_door, ix100, iz100, spare; } SaveRec;
typedef struct { unsigned magic; short beat, day; short min, cash, health, rep; short mh_day, hi_viper, hi_pill, hi_dream; } SaveOld;   /* 24-byte record of the 23 December build */
#define SAVE_MAGIC 0x53445343u   /* "CSDS" (DS save: adds the Moonlight Holler day and the three arcade high scores) */
static int have_save; static SaveRec save_rec;
static void save_game(void)
{
    SaveRec r; memset(&r, 0, sizeof r);
    r.magic = SAVE_MAGIC; r.beat = (short)cur_beat; r.day = (short)game_day; r.min = (short)game_min; r.cash = (short)cash; r.health = (short)health; r.rep = (short)shop_rep;
    r.mh_day = (short)mh_day; r.hi_viper = (short)arc_hi[0]; r.hi_pill = (short)arc_hi[1]; r.hi_dream = (short)arc_hi[2];
    r.px16 = (short)(p_x * 16.0f); r.pz16 = (short)(p_z * 16.0f); r.yaw100 = (short)(p_yaw * 100.0f); r.room = (short)room; r.room_door = (short)room_door;
    if (room >= 0) { r.ix100 = (short)(ix * 100.0f); r.iz100 = (short)(iz * 100.0f); }
    h_save_write(&r, sizeof r); save_rec = r; have_save = 1;
}
static void save_probe(void)
{
    SaveRec r; SaveOld o; have_save = 0; memset(&r, 0, sizeof r);
    if (h_save_read(&r, sizeof r) && r.magic == SAVE_MAGIC && r.beat >= 0 && r.beat <= NBEATS) { save_rec = r; have_save = 1; }
    else if (h_save_read(&o, sizeof o) && o.magic == SAVE_MAGIC && o.beat > 0 && o.beat <= NBEATS)
    {   /* old 24-byte record: keep the chapter and stats, put the player at the Quick Mart start */
        r.magic = SAVE_MAGIC; r.beat = o.beat; r.day = o.day; r.min = o.min; r.cash = o.cash; r.health = o.health; r.rep = o.rep;
        r.mh_day = o.mh_day; r.hi_viper = o.hi_viper; r.hi_pill = o.hi_pill; r.hi_dream = o.hi_dream; r.room = -1; r.room_door = -1;
        r.px16 = (short)((SPOT_START_X + 0.5f) * CS * 16.0f); r.pz16 = (short)((SPOT_START_Y + 0.5f) * CS * 16.0f); r.yaw100 = 314;
        save_rec = r; have_save = 1;
    }
    if (have_save) { mh_day = save_rec.mh_day; arc_hi[0] = save_rec.hi_viper; arc_hi[1] = save_rec.hi_pill; arc_hi[2] = save_rec.hi_dream; }
}
static void save_erase(void) { SaveRec r; memset(&r, 0, sizeof r); h_save_write(&r, sizeof r); have_save = 0; }
static void next_beat(void) { cur_beat++; if (cur_beat < NBEATS) { char s[48]; strcpy(s, "NEW OBJECTIVE"); say(s); } save_game(); }
/* ---- pause menu (in-game save): RESUME / SAVE GAME / EXIT TO TITLE. The row geometry is shared with the touch map in main.c ---- */
#define PAUSE_N 3
#define PM_X 24
#define PM_Y 56
#define PM_W 208
#define PM_H 26
#define PM_STEP 32
static int pause_tap = -1;             /* pause row tapped on the DS touch panel this frame (-1 = none) */
static int pause_sel, pause_msg_t, pause_age; static char pause_msg[32];
static void pause_input(unsigned kd)
{
    pause_age++;
    if (pause_tap >= 0)
    {   /* a tap picks and confirms the row; taps in the first frames after the menu opens are the tail of the touch that paused the game */
        if (pause_age >= 4) { pause_sel = pause_tap > PAUSE_N - 1 ? PAUSE_N - 1 : pause_tap; kd |= K_KICK; }
        pause_tap = -1;
    }
    if (kd & K_UP) { if (pause_sel > 0) pause_sel--; h_blip(900, 0); }
    if (kd & K_DOWN) { if (pause_sel < PAUSE_N - 1) pause_sel++; h_blip(900, 0); }
    int act = -1;
    if (kd & K_KICK) act = pause_sel;
    else if (kd & (K_START | K_RELOAD)) act = 0;   /* START or B: back to play */
    if (act == 0) { pause_t = 0; pause_msg_t = 0; return; }
    if (act == 1)
    {   save_game(); int m = h_save_media();
        strcpy(pause_msg, m == 1 ? "SAVED TO CART CHIP" : m == 2 ? "SAVED TO SD CARD" : "SAVED - NO SAVE CHIP"); pause_msg_t = 180; h_blip(1400, 0);
    }
    else if (act == 2)
    {   save_game(); pause_t = 0; pause_msg_t = 0; pause_sel = 0; gs_state = GS_TITLE; dq_n = 0; sc_cur = 0;
        if (in_car >= 0) { cars[in_car].driver = -1; cars[in_car].speed = 0; in_car = -1; }
    }
}
static void continue_game(void)     /* restore the saved chapter, clock, cash, health, position and room */
{
    gs_state = GS_PLAY; cur_beat = save_rec.beat; game_day = save_rec.day; game_min = (float)save_rec.min; cash = save_rec.cash; health = save_rec.health; shop_rep = save_rec.rep;
    mh_day = save_rec.mh_day; arc_hi[0] = save_rec.hi_viper; arc_hi[1] = save_rec.hi_pill; arc_hi[2] = save_rec.hi_dream;
    if (in_car >= 0) { cars[in_car].driver = -1; cars[in_car].speed = 0; in_car = -1; }
    wanted = 0; crime_clock = 0; dq_n = 0; sc_cur = 0; pause_t = 0; card_t = 0;
    if (save_rec.room >= 0)
    {   enter_room(save_rec.room, save_rec.room_door); ix = save_rec.ix100 / 100.0f; iz = save_rec.iz100 / 100.0f;
        if (ix < 0.5f || ix > ROOM_W - 0.5f) ix = ROOM_W / 2; if (iz < 0.8f || iz > ROOM_D - 0.3f) iz = ROOM_D - 1.5f;
    }
    else
    {   room = -1; room_door = -1; p_x = save_rec.px16 / 16.0f; p_z = save_rec.pz16 / 16.0f; p_yaw = save_rec.yaw100 / 100.0f; cam_yaw = p_yaw;
        if (p_x <= 0 || p_z <= 0) { p_x = (SPOT_START_X + 0.5f) * CS; p_z = (SPOT_START_Y + 0.5f) * CS; }
    }
    say("GAME LOADED");
}
static void start_script(const SL *s) { sc_cur = s; sc_wait_choice = 0; sc_skip = 0; }
static void card_begin(int n) { card_n = n; card_t = 0; gs_state = GS_CARD; dq_n = 0; }
static int script_step(void)       /* returns 1 while a script is running */
{
    if (!sc_cur) return 0; if (dialog_active() || card_t < 0) return 1;
    if (sc_wait_choice) { int r = dialog_result(); if (r < 0) return 1; fl_choice = r; sc_wait_choice = 0; }
    while (sc_cur->w)
    {   const SL *e = sc_cur++; if (sc_skip > 0) { sc_skip--; continue; }
        if (e->w[0] != '@') { say_d(e->w[0] ? e->w : "", e->t); return 1; }
        const char *c = e->w + 1;
        if (!strcmp(c, "CARD")) { card_begin(atoi(e->t)); return 1; }
        else if (!strcmp(c, "CASH")) { int v = atoi(e->t); cash += v; if (cash < 0) cash = 0; char s[32]; strcpy(s, v >= 0 ? "+$" : "-$"); itoa_(v >= 0 ? v : -v, s + 2); say(s); h_blip(1200, 0); }
        else if (!strcmp(c, "PHONE")) { char from[24]; strncpy(from, e->t, 23); from[23] = 0; char *p = strchr(from, '|'); if (p) { *p = 0; phone_text(from, p + 1 - from + e->t); } }
        else if (!strcmp(c, "CHOICE")) { say_choice("", "WHAT DO YOU DO?", e->t); sc_wait_choice = 1; return 1; }
        else if (!strcmp(c, "IF")) { int r = e->t[0] - '0', n = atoi(e->t + 2); if (fl_choice != r) sc_skip = n; }
        else if (!strcmp(c, "SET")) { if (!strncmp(e->t, "end=", 4)) fl_end = atoi(e->t + 4); else if (!strncmp(e->t, "basq=", 5)) fl_basq = atoi(e->t + 5); }
        else if (!strcmp(c, "SLEEP")) { game_min = 8 * 60; game_day++; health = 100; clear_wanted(); }
        else if (!strcmp(c, "ROOM")) { int t = !strcmp(e->t, "loft") ? R_LOFT : !strcmp(e->t, "hotel") ? R_HOTEL : R_SET; enter_room(t, -1); }
        else if (!strcmp(c, "LEAVE")) { if (room >= 0) { int bd = -1; room = -1; (void)bd; if (cur_beat < NBEATS && BEATS[cur_beat].kind == BK_SPOT) { place_player((SPOT_XY[BEATS[cur_beat].where][0] + 0.5f) * CS, (SPOT_XY[BEATS[cur_beat].where][1] + 1.5f) * CS, PI_H); } else if (room_door >= 0) leave_room(); } }
        else if (!strcmp(c, "STARS")) { wanted = (float)atoi(e->t); crime_clock = 0; }
        else if (!strcmp(c, "END")) { gs_state = GS_END; end_t = 0; room = -1; return 1; }
    }
    sc_cur = 0; if (room >= 300 && !(cur_beat < NBEATS && BEATS[cur_beat].kind == BK_SPOT)) { }
    if (room >= 300) { room = -1; if (cur_beat < NBEATS && BEATS[cur_beat].kind == BK_SPOT) place_player((SPOT_XY[BEATS[cur_beat].where][0] + 0.5f) * CS, (SPOT_XY[BEATS[cur_beat].where][1] + 1.5f) * CS, PI_H); }
    next_beat(); return 0;
}
/* what each shop says when it is not the current objective */
static void ambient_door(int fac, int di)
{
    switch (fac)
    {   case 1: clear_wanted(); say("NEUTRAL GROUND. NOBODY THROWS HANDS"); break;
        case 2: say_d("MR. SHARMA", "Take some tea masala for your mother. Tell her I said hello."); break;
        case 3: say_d("PANDIT-JI", "Sit. Have chai. Even the busy road is quiet in here."); break;
        case 4: say_d("GYM OWNER", "Steve's in the back hitting the bag. Says you should come to ICW Friday. Front row."); break;
        case 5: say_d("NURSE", "Walk-ins wait. Unless you're bleeding. Are you bleeding?"); break;
        case 6: say_d("DESK SERGEANT", wanted > 0 ? "You look familiar. Don't go anywhere." : "Lost and found is closed. Everything is lost."); break;
        case 7: say_d("NURSE", "You're all patched up. Health restored."); health = 100; break;
        case 8: say_d("DR. VANE", "Same time next week. And Austin... notice who is watching."); break;
        case 9: say_d("MALL COP", "Towne Center closes at nine. The pretzel place closes whenever it feels like it."); break;
        case 10: say_choice("CLERK", "Snacks are two bucks. Gas is for cars, which you may or may not own.", "Buy snacks ($2)|Leave"); pending = 6; break;
        case 11: say_d("JOE", "Shh. I'm on level 9 of Hounds Reloaded. The cameras in here are pointed at ME."); break;
        default: if (doors[di].fac >= 200) { if (!strcmp(doors[di].name, "MOM")) say_d("MOM", "You're home! Eat something. Don't let the store eat your whole life."); else say_d("MRS. OKAFOR", "The estate sale is next week. Don't touch the clocks."); } break;
    }
}
static void door_enter(int di)
{
    int fac = doors[di].fac; enter_room(fac, di);
    if (cur_beat < NBEATS && BEATS[cur_beat].kind == BK_DOOR && BEATS[cur_beat].where == fac) { start_script(BEATS[cur_beat].script); return; }
    ambient_door(fac, di);
}
static const char *HINT_NONE = "";
static void story_update(unsigned kd)
{
    if (script_step()) return;
    if (cur_beat >= NBEATS) return;
    const Beat *b = &BEATS[cur_beat];
    if (room >= 0) { if (b->kind == BK_THIEVES && room == b->where && caught3 >= b->arg) start_script(b->script); return; }
    if (b->kind == BK_THIEVES && caught3 >= b->arg && 0) start_script(b->script);
    float tx, tz;
    if ((b->kind == BK_SPOT) && beat_target(&tx, &tz) && d2(p_x, p_z, tx, tz) < 5.5f * 5.5f && (kd & K_KICK)) {
        if (b->where == SP_BUS && cash < b->arg) { say("TICKET IS $100. YOU'RE SHORT"); return; }
        start_script(b->script); if (b->where == SP_BUS && cash >= b->arg) { }
        return; }
    if (b->kind == BK_STARS && wanted <= 0) { if (crime_clock > 0.5f || 1) start_script(b->script); return; }
    if (b->kind == BK_DRIVE && in_car >= 0 && beat_target(&tx, &tz) && d2(p_x, p_z, tx, tz) < 6.0f * 6.0f) { start_script(b->script); return; }
    if (b->kind == BK_DOOR && b->arg && cash < b->arg) { }
    (void)HINT_NONE;
}

static int near_door_now(void) { int cx = (int)floori(p_x / CS), cy = (int)floori(p_z / CS); for (int i = 0; i < DOOR_N; i++) if (f_abs(doors[i].x - cx) <= 1 && doors[i].y + 1 >= cy - 1 && doors[i].y + 1 <= cy + 1) return 1; return 0; }
/* ================= outside: the player on foot and in a car ================= */
static int near_car = -1;
static int near_door_now(void);
static void outside_update(unsigned kd, unsigned kh, int sx, int sy)
{
    const float dt = 1.0f / 60.0f; (void)dt;
    /* C-LEFT / C-RIGHT glance sideways and spring back; C-DOWN switches third person <-> first person */
    if (kh & K_SL) look_off += 0.05f; else if (kh & K_SR) look_off -= 0.05f; else look_off *= 0.8f;
    if (look_off > 1.5f) look_off = 1.5f; if (look_off < -1.5f) look_off = -1.5f;
    if ((kd & K_USE) && !dialog_active()) view_first ^= 1;
    float ix_ = sx / 100.0f, iy_ = sy / 100.0f; if (kh & K_LEFT) ix_ = -1; if (kh & K_RIGHT) ix_ = 1; if (kh & K_UP) iy_ = 1; if (kh & K_DOWN) iy_ = -1;
    if (dialog_active()) { ix_ = iy_ = 0; }
    if (enter_t > 0)
    {   /* getting into a car: walk to the driver's door, then drop into the seat */
        Car *c = &cars[enter_car]; float a = c->a + PI_H / 2, tx = c->x + f_cos(a) * 1.3f, tz = c->z + f_sin(a) * 1.3f;
        c->speed = 0; p_x += (tx - p_x) * 0.3f; p_z += (tz - p_z) * 0.3f;
        cam_yaw += f_wrap(p_yaw + look_off - cam_yaw) * 0.15f;
        if (--enter_t == 0) { in_car = enter_car; c->driver = 0; c->parked = 0; p_speed = 0; h_blip(700, 0); }
        return;
    }
    if (in_car >= 0)
    {   Car *c = &cars[in_car]; float steer = ix_; if (steer > 1) steer = 1; if (steer < -1) steer = -1;
        if (dialog_active()) car_physics(c, 0, 1, 0, 0); else car_physics(c, (kh & K_KICK) ? 1 : 0, (kh & K_RELOAD) ? 1 : 0, steer, (kh & K_FIRE) ? 1 : 0);
        if (iy_ < -0.5f && !(kh & K_KICK)) car_physics(c, 0, 0, 0, 0);
        p_x = c->x; p_z = c->z; p_yaw = PI_H / 2 - c->a; p_speed = c->speed;
        cam_yaw += f_wrap(p_yaw + look_off - cam_yaw) * 0.12f;
        if (f_abs(c->speed) > 2.0f) car_hits_ped(c);
        if ((kd & K_GREN) && f_abs(c->speed) < 4) { c->driver = -1; c->speed = 0; in_car = -1; float a = c->a + PI_H / 2; p_x = c->x + f_cos(a) * 2.2f; p_z = c->z + f_sin(a) * 2.2f; if (blocked(p_x, p_z, P_R)) { p_x = c->x - f_cos(a) * 2.2f; p_z = c->z - f_sin(a) * 2.2f; } }
        return;
    }
    if (p_down > 0)
    {   /* knocked down by a car: slide along the road, then get up */
        const float dt = 1.0f / 60.0f; p_down--; p_speed = 0;
        move_slide(&p_x, &p_z, p_kvx * dt, p_kvz * dt, P_R); p_kvx *= 0.93f; p_kvz *= 0.93f;
        cam_yaw += f_wrap(p_yaw + look_off - cam_yaw) * 0.10f;
        if (p_down == 0) say("ON YOUR FEET");
        return;
    }
    /* on foot (GTA 3rd person): stick left/right turns you, up/down walks forward/back; the camera stays behind where you face */
    p_yaw += ix_ * ((kh & K_ABIL) ? 0.07f : 0.055f); p_yaw = f_wrap(p_yaw);
    if (f_abs(iy_) > 0.15f || f_abs(ix_) > 0.15f)
    {   float sp = (iy_ >= 0 ? WALK : WALK * 0.55f) * f_abs(iy_) * ((kh & K_ABIL) ? RUN_MUL : 1.0f); if (iy_ < 0) sp = -sp; p_speed = f_abs(sp);
        float dx = f_sin(p_yaw) * sp, dz = f_cos(p_yaw) * sp; int moved = 0; if (!blocked(p_x + dx, p_z, P_R)) { p_x += dx; moved = 1; } if (!blocked(p_x, p_z + dz, P_R)) { p_z += dz; moved = 1; }
        if (moved && sp != 0) p_walk += f_abs(sp) * 3.2f; if (sp == 0) p_speed = 0;
    }
    else p_speed = 0;
    cam_yaw += f_wrap(p_yaw + look_off - cam_yaw) * 0.18f;
    /* cars are solid on foot (GTA): push the player out of any car body (4.6 x 2.0 m, turned with the car) */
    for (int i = 0; i < MAX_CARS; i++) { const Car *c = &cars[i]; if (!c->active) continue;
        float dx = p_x - c->x, dz = p_z - c->z; if (dx * dx + dz * dz > 16.0f) continue;
        float ca = f_cos(c->a), sa = f_sin(c->a), along = dx * ca + dz * sa, side = -dx * sa + dz * ca, hl = 2.3f + P_R, hw = 1.0f + P_R;
        if (f_abs(along) < hl && f_abs(side) < hw) {
            if (hl - f_abs(along) < hw - f_abs(side)) along = along < 0 ? -hl : hl; else side = side < 0 ? -hw : hw;
            float nx = c->x + along * ca - side * sa, nz = c->z + along * sa + side * ca;
            if (!blocked(nx, nz, P_R)) { p_x = nx; p_z = nz; }
        } }
    if (punch_t > 0) punch_t--;
    if ((kd & K_RELOAD) && !dialog_active())
    {   punch_t = 12; for (int i = 0; i < MAX_PEDS; i++) { Ped *q = &peds[i]; if (!q->active || q->down) continue; float dx = q->x - p_x, dz = q->z - p_z; if (dx * dx + dz * dz < 3.2f && dx * f_sin(p_yaw) + dz * f_cos(p_yaw) > 0) { ped_attacked(q); break; } } }
    {   int best = -1; float bd = 30; for (int i = 0; i < MAX_CARS; i++) { if (!cars[i].active) continue; float d = d2(cars[i].x, cars[i].z, p_x, p_z); if (d < bd) { bd = d; best = i; } }
        near_car = best >= 0 && bd < 14.0f ? best : -1;
        int want = (kd & K_GREN) || ((kd & K_KICK) && near_car >= 0 && bd < 14.0f);
        if (want && best >= 0 && !dialog_active())
        {   Car *c = &cars[best];
            if (c->driver == 1) { for (int j = 0; j < MAX_PEDS; j++) if (!peds[j].active) { spawn_ped(&peds[j], 0); peds[j].x = c->x + 2; peds[j].z = c->z; peds[j].flee = 400; peds[j].active = 1; break; } crime(c->cop ? 3 : 2); } else if (c->locked != 2) crime(1);
            c->driver = 0; c->parked = 0; c->speed = 0; enter_car = best; enter_t = 14; p_speed = 0; h_blip(500, 0); return; } }
    near_door = -1; { int cx = (int)floori(p_x / CS), cy = (int)floori(p_z / CS); for (int i = 0; i < DOOR_N; i++) if (f_abs(doors[i].x - cx) <= 1 && doors[i].y + 1 >= cy - 1 && doors[i].y + 1 <= cy + 1 && f_abs(doors[i].x - cx) <= 1) near_door = i; }
    if (near_door >= 0 && !dialog_active() && ((kd & K_KICK) || (p_speed > 0 && f_cos(p_yaw) * 0 + (doors[near_door].y + 0.9f) * CS - p_z > -2.2f && p_z < (doors[near_door].y + 1.0f) * CS && f_sin(p_yaw) * 0 + f_cos(p_yaw) < -0.3f))) { door_enter(near_door); return; }
    if ((kd & K_KICK) && !dialog_active() && near_door < 0)
    {   Ped *best = 0; float bd = 6.0f; for (int i = 0; i < MAX_PEDS; i++) { if (!peds[i].active || peds[i].down) continue; float d = d2(peds[i].x, peds[i].z, p_x, p_z); if (d < bd) { bd = d; best = &peds[i]; } }
        if (best)
        {   const Pers *pe = &PERS[best->pers];
            if (best->kind == 1) say_d("OFFICER", "Keep moving.");
            else if (best->fight > 0) say_d(pe->who, pe->fight[rndi(3)]);
            else if (best->cower > 0) say_d(pe->who, pe->cower[rndi(2)]);
            else if (wanted >= 1) say_d(pe->who, "Are you filming this? That's the Quick Mart guy.");
            else say_d(pe->who, pe->talk[rndi(5)]); } }
}
static void world_update(void)
{
    fx_update(); if (shake_t > 0) { shake_t -= 0.05f; if (shake_t < 0) shake_t = 0; }
    for (int i = 0; i < MAX_CARS; i++) { Car *c = &cars[i]; if (!c->active) continue; if (c->dmg > 20 && rndf() < 0.10f) fx_burst(FX_SMOKE, c->x + (rndf() - 0.5f) * 1.8f, 1.15f, c->z + (rndf() - 0.5f) * 1.8f, 1, 0.5f, 0.9f); }
    int nped = night_amt() > 0.5f ? 6 : 10, cops = 0;
    for (int i = 0; i < MAX_PEDS; i++) { Ped *p = &peds[i]; if (p->active && d2(p->x, p->z, p_x, p_z) > 95 * 95) p->active = 0; if (p->active && p->kind == 1) cops++; }
    int want_cops = wanted >= 4 ? 3 : wanted >= 2 ? 2 : wanted >= 1.5f ? 1 : 0;
#ifdef STORE_DS_GL
    unsigned w0 = G_TNOW();
#endif
    for (int i = 0, n = 0; i < MAX_PEDS; i++) { Ped *p = &peds[i]; if (!p->active) { if (cops < want_cops) { spawn_ped(p, 1); cops++; } else if (n < nped && rndi(16) == 0) spawn_ped(p, 0); } if (p->active) { n++; ped_update(p); } }
#ifdef STORE_DS_GL
    dbg_pt_ped = (unsigned short)(G_TNOW() - w0); w0 = G_TNOW();
#endif
    int cc = 0; for (int i = 0; i < MAX_CARS; i++) { Car *c = &cars[i]; if (i == in_car) continue; if (c->active && !c->parked && d2(c->x, c->z, p_x, p_z) > 130 * 130) c->active = 0; if (c->active && c->cop) cc++; }
    int want_cc = wanted >= 3 ? (wanted >= 4.5f ? 2 : 1) : 0;
    for (int i = 4; i < MAX_CARS; i++) { Car *c = &cars[i]; if (i == in_car) continue; if (c->active && rndi(32) == 0) { if (cc < want_cc) { spawn_car(c, 1); cc++; } else spawn_car(c, 0); } if (c->active) traffic_update(c); }
#ifdef STORE_DS_GL
    dbg_pt_car = (unsigned short)(G_TNOW() - w0);
#endif
    for (int i = 0; i < 4; i++) if (i != in_car && cars[i].active && cars[i].driver != 0) cars[i].speed *= 0.9f;
    crime_clock += 1.0f / 60.0f; if (wanted > 0 && crime_clock > 12.0f) { wanted -= 1; if (wanted < 0) wanted = 0; crime_clock = 0; }
    if (in_car >= 0 && f_abs(cars[in_car].speed) > 3) busted_clock = 0;
    if (busted_clock > 1.2f) { busted_clock = 0; cash -= cash / 4; banner("BUSTED", "POLICING AS A GAME MECHANIC", 150); if (in_car >= 0) { cars[in_car].driver = -1; in_car = -1; } clear_wanted(); place_player((SPOT_PD_DOOR_X + 0.5f) * CS, (SPOT_PD_DOOR_Y + 1.6f) * CS, PI_H); }
    if (wanted == 0) busted_clock = 0;
    if (health <= 0) { health = 100; cash -= cash / 10; banner("WASTED", "THE SHOW NEVER ENDS", 150); if (in_car >= 0) { cars[in_car].driver = -1; in_car = -1; } clear_wanted(); place_player((SPOT_HOSPITAL_X + 0.5f) * CS, (SPOT_HOSPITAL_Y + 0.6f) * CS, PI_H); }
    if (health < 100 && rndi(64) == 0) health++;
}
static void world_init_actors(void)
{
    memset(peds, 0, sizeof peds); memset(cars, 0, sizeof cars);
    Car *c = &cars[0]; c->x = (SPOT_PICKUP_X + 0.5f) * CS; c->z = (SPOT_PICKUP_Y + 0.5f) * CS; c->a = -PI_H / 2; c->color = 0; c->active = 1; c->parked = 1; c->driver = -1; c->locked = 2; c->kindc = 1;
    for (int i = 1; i < 4; i++) { c = &cars[i]; c->x = (40 + i * 3) * CS; c->z = (SPOT_MALL_LOT_Y + 0.5f) * CS; c->a = PI_H / 2; c->color = 1 + i; c->active = 1; c->parked = 1; c->driver = -1; }
}

/* ================= drawing the town ================= */
static Look NPC_LOOKS_STEVE, NPC_LOOKS_REBECCA;
static void label3(float x, float y, float z, const char *s, u16 col)      /* storefront names: a screen-space label at a world point (only when facing the front) */
{
    float dx = x - camx, dy = y - camy, dz = z - camz; float cz = dx * Fx + dy * Fy + dz * Fz; if (cz < 3 || cz > 52) return; float cx = dx * Rx + dz * Rz, cy = dx * Ux + dy * Uy + dz * Uz;
    int sx = SW / 2 + (int)(cx / cz * EYE_FOC), sy = SH / 2 - (int)(cy / cz * EYE_FOC); int n = (int)strlen(s); if (sx < n * 4 || sx > SW - n * 4 || sy < 4 || sy > SH - 12) return;
    txt(sx - n * 4 + 1, sy + 1, s, RGB15(1, 1, 2), 1); txt(sx - n * 4, sy, s, col, 1);
}
static void draw_labels(void)
{
    for (int i = 0; i < BLD_N; i++) { const bld_t *b = &blds[i]; float zf = (b->y + b->h) * CS; if (camz < zf + 1) continue; float cx = (b->x + b->w * 0.5f) * CS; label3(cx, (b->height > 7 ? 5.3f : 4.3f), zf + 0.3f, facade_name[b->fac], RGB15(31, 31, 22)); }
}
static void world_marker(void)
{
    float tx, tz; if (!beat_target(&tx, &tz)) return; float bob = f_sin(frames * 0.08f) * 0.3f; float d = dist3(tx, 1, tz); if (d > 140) return;
    abox(tx, 5.0f + bob, tz, 0.35f, 0.5f, 0.35f, 31, 28, 4); abox(tx, 8.0f, tz, 0.08f, 3.0f, 0.08f, 28, 25, 4); abox(tx, 3.9f + bob, tz, 0.15f, 0.4f, 0.15f, 31, 28, 4);
}
/* sky extras: Mount Rainier on the south-east horizon and drifting clouds, painted straight into the world buffer */
static void sky_extras(void)
{
    float k = light_k(); if (k < 0.12f) k = 0.12f; float yh = WH / 2 - FOCW * 0.245f; const float az = 0.9f;
    for (int x = 0; x < WW; x++)
    {   float a = cam_yaw + (x - WW / 2) / (float)FOCW, dd = f_wrap(a - az), ad = f_abs(dd); if (ad > 0.34f) continue;
        float h = (1.0f - ad / 0.34f) * 26.0f; h += f_sin(dd * 38.0f) * 1.6f + f_sin(dd * 91.0f) * 0.7f; if (ad < 0.04f) h += 3.0f; int top = (int)(yh - h); if (top < 0) top = 0;
        for (int y = top; y < (int)yh && y < WH; y++) { int snow = (yh - y) > h * 0.55f; int r = snow ? 29 : 11, g = snow ? 30 : 13, b = snow ? 31 : 19; if (!snow && ((x + y) & 3) == 0) { r -= 1; g -= 1; } wb[y * WW + x] = shade_col(r, g, b, k, 0.0f); }
    }
    float night = night_amt(); if (night > 0.7f) return;
    for (int c = 0; c < 5; c++)
    {   float az2 = c * 1.3f + game_min * 0.0006f, dd = f_wrap(az2 - cam_yaw); if (f_abs(dd) > 0.7f) continue; int cx = WW / 2 + (int)(dd * FOCW), cy = (int)(yh - 38 - (c * 7) % 16), w = 14 + (c * 5) % 12;
        for (int row = -2; row <= 2; row++) { int ww = w - row * row * 2; for (int x = cx - ww; x <= cx + ww; x++) if (x >= 0 && x < WW && cy + row >= 0 && cy + row < WH) { int cr = row < 1 ? 29 : 22, cg = row < 1 ? 29 : 23, cb = row < 1 ? 30 : 27; wb[(cy + row) * WW + x] = shade_col(cr, cg, cb, k, 0.0f); } }
    }
}
static void render_world2(void) { scene_render(); }

/* ================= HUD ================= */
static void clock_str(char *o) { int h = (int)(game_min / 60), m = (int)game_min % 60, ap = h >= 12; int hh = h % 12; if (!hh) hh = 12; char t[8]; itoa_(hh, t); strcpy(o, t); o += strlen(t); *o++ = ':'; *o++ = '0' + m / 10; *o++ = '0' + m % 10; strcpy(o, ap ? " PM" : " AM"); }
/* DS: the radar moved to the bigger bottom screen. radar_at() draws a CELLS x CELLS map square of RS pixels at (RX,RY) into fb. */
static void radar_at(int RX, int RY, int RS, int CELLS)
{
    const int PX = RS / CELLS;
    rect(RX - 2, RY - 2, RS + 4, RS + 4, RGB15(2, 2, 3)); rect(RX - 1, RY - 1, RS + 2, RS + 2, RGB15(10, 10, 12));
    int pcx = (int)(p_x / CS), pcy = (int)(p_z / CS);
    for (int j = 0; j < CELLS; j++) for (int i = 0; i < CELLS; i++)
    {   int cx = pcx - CELLS / 2 + i, cy = pcy - CELLS / 2 + j; u16 c;
        if (cx < 0 || cy < 0 || cx >= WORLD_W || cy >= WORLD_H) c = RGB15(2, 3, 2);
        else { int k = world_grid[cy][cx]; if (k == T_BUILDING) c = RGB15(24, 10, 8); else if (k == T_HOUSE) c = RGB15(18, 14, 12); else if (k == T_WATER) c = RGB15(5, 11, 20); else if (k == T_TREE || k == T_BUSH) c = RGB15(3, 9, 4); else if (k >= T_ROAD_HN && k <= T_ROAD_X) c = RGB15(7, 7, 8); else if (k == T_CROSS_H || k == T_CROSS_V) c = RGB15(12, 12, 12); else if (k == T_SIDEWALK || k == T_PARKING) c = RGB15(15, 15, 15); else if (k == T_SAND) c = RGB15(20, 18, 12); else c = RGB15(7, 15, 6); }
        { int bx = RX + i * PX, by = RY + j * PX; if (bx >= 0 && bx + PX <= SW && by >= 0 && by + PX <= SH) { for (int dy = 0; dy < PX; dy++) { u16 *row = fb + (by + dy) * SW + bx; for (int dx = 0; dx < PX; dx++) row[dx] = TOPIX(c); } } else for (int dy = 0; dy < PX; dy++) for (int dx = 0; dx < PX; dx++) put(bx + dx, by + dy, c); }
    }
    for (int i = 0; i < MAX_PEDS; i++) if (peds[i].active && peds[i].kind == 1) { int bx = RX + (int)((peds[i].x / CS - pcx + CELLS / 2) * PX), by = RY + (int)((peds[i].z / CS - pcy + CELLS / 2) * PX); if (bx > RX && bx < RX + RS - 2 && by > RY && by < RY + RS - 2) rect(bx, by, 2, 2, (frames >> 3) & 1 ? RGB15(31, 4, 4) : RGB15(4, 6, 31)); }
    float tx, tz; if (beat_target(&tx, &tz)) { float fx = tx / CS - pcx + CELLS / 2, fz = tz / CS - pcy + CELLS / 2; if (fx < 1) fx = 1; if (fx > CELLS - 2) fx = CELLS - 2; if (fz < 1) fz = 1; if (fz > CELLS - 2) fz = CELLS - 2; if ((frames >> 4) & 1) rect(RX + (int)(fx * PX) - 1, RY + (int)(fz * PX) - 1, 4, 4, RGB15(31, 28, 3)); else rect(RX + (int)(fx * PX), RY + (int)(fz * PX), 2, 2, RGB15(31, 28, 3)); }
    int mx = RX + RS / 2, my = RY + RS / 2; rect(mx - 2, my - 2, 4, 4, RGB15(31, 31, 31)); rect(mx - 1, my - 1, 2, 2, RGB15(4, 24, 4)); txt(RX + RS - 8, RY + 1, "N", RGB15(31, 31, 31), 1);
}
static int wrap_text(int x, int y, const char *s, int maxc, u16 col)
{
    char line[48]; while (*s) { int n = (int)strlen(s), cut = n > maxc ? maxc : n; if (n > maxc) { while (cut > 0 && s[cut] != ' ') cut--; if (!cut) cut = maxc; } memcpy(line, s, cut); line[cut] = 0; txt(x, y, line, col, 1); y += 10; s += cut; while (*s == ' ') s++; } return y;
}
static void hud(void)
{
    char t[24], b[48];
#ifndef STORE_DS_GL
    rect(176, 4, 76, 34, RGB15(2, 2, 5)); clock_str(t); txt(180, 6, t, RGB15(31, 31, 31), 1); strcpy(b, "DAY "); itoa_(game_day, b + 4); txt(180, 16, b, RGB15(20, 24, 31), 1);
    b[0] = '$'; itoa_(cash, b + 1); txt(180, 26, b, RGB15(8, 31, 8), 1);
    rect(176, 40, 76, 5, RGB15(3, 3, 3)); rect(177, 41, (health < 0 ? 0 : health) * 74 / 100, 3, RGB15(31, 6, 6));
    if (wanted > 0) for (int i = 0; i < 5; i++) { u16 c = (float)i < wanted ? (((frames >> 3) & 1) ? RGB15(31, 6, 6) : RGB15(8, 8, 31)) : RGB15(6, 6, 7); rect(178 + i * 14, 48, 12, 9, c); }
    if (cur_beat < NBEATS && !dialog_active()) { rect(4, 4, 168, 34, RGB15(1, 1, 4)); wrap_text(8, 6, BEATS[cur_beat].obj, 20, RGB15(31, 28, 6)); }
    if (in_car >= 0) { char s[16]; s[0] = 0; itoa_((int)(f_abs(cars[in_car].speed) * 3.6f), s); strcat(s, " KMH"); rect(176, 62, 76, 12, RGB15(1, 1, 4)); txt(180, 64, s, RGB15(31, 31, 31), 1); }
#else
    (void)t; (void)b;   /* DS hardware-3D build: the clock, cash, health, objective and radar live on the lower-screen panel */
#endif
#ifdef STORE_DS_GL
    if (msg_t > 0 && !dialog_active()) { char m[32]; int n = (int)strlen(msg); if (n > 28) n = 28; memcpy(m, msg, n); m[n] = 0; rect(SW / 2 - n * 4 - 8, 93, n * 8 + 16, 14, RGB15(1, 1, 4)); txt_c(SW / 2, 96, m, RGB15(31, 31, 18), 1); }
#else
    if (msg_t > 0 && !dialog_active()) { char m[32]; int n = (int)strlen(msg); if (n > 28) n = 28; memcpy(m, msg, n); m[n] = 0; rect(SW / 2 - n * 4 - 6, 150, n * 8 + 12, 14, RGB15(1, 1, 4)); txt_c(SW / 2, 153, m, RGB15(31, 31, 18), 1); }
#endif
    if (banner_t > 0) {
#ifdef STORE_DS_GL
        rect(0, 62, SW, 38, RGB15(1, 1, 4)); txt_c(SW / 2, 68, banner_a, RGB15(31, 31, 31), 2); txt_c(SW / 2, 86, banner_b, RGB15(22, 26, 31), 1);
#else
        txt_c(SW / 2, 70, banner_a, RGB15(31, 31, 31), 2); txt_c(SW / 2, 90, banner_b, RGB15(22, 26, 31), 1);
#endif
    }
#ifndef STORE_DS_GL
    if (near_door >= 0 && room < 0 && !dialog_active() && in_car < 0) { char d[48]; strcpy(d, "A: ENTER "); strcat(d, doors[near_door].name); if (strlen(d) > 30) d[30] = 0; rect(SW / 2 - (int)strlen(d) * 4 - 6, 134, (int)strlen(d) * 8 + 12, 14, RGB15(1, 1, 4)); txt_c(SW / 2, 137, d, RGB15(31, 31, 31), 1); }
    else if (room < 0 && in_car < 0 && !dialog_active() && cur_beat < NBEATS && BEATS[cur_beat].kind == BK_SPOT) { float tx, tz; if (beat_target(&tx, &tz) && d2(p_x, p_z, tx, tz) < 30) { rect(SW / 2 - 40, 134, 80, 14, RGB15(1, 1, 4)); txt_c(SW / 2, 137, "A: TALK", RGB15(31, 31, 31), 1); } }
#else
    if (room < 0 && in_car < 0 && !dialog_active() && cur_beat < NBEATS && BEATS[cur_beat].kind == BK_SPOT && near_door < 0) { float tx, tz; if (beat_target(&tx, &tz) && d2(p_x, p_z, tx, tz) < 30) { rect(SW / 2 - 48, 89, 96, 14, RGB15(1, 1, 4)); txt_c(SW / 2, 92, "A: TALK", RGB15(31, 31, 31), 1); } }
#endif
    if (room >= 0 && !dialog_active() && gs_state == GS_PLAY && !pause_t)
    {
#ifndef STORE_DS_GL
        if (room == 1) { char s[48], n[8]; strcpy(s, "A:RING B:TACKLE X:PRODUCE "); itoa_(caught3, n); strcat(s, n); rect(4, 172, 248, 12, RGB15(1, 1, 4)); txt(6, 174, s, RGB15(26, 26, 31), 1); }
        else if (room == 11) { rect(4, 172, 248, 12, RGB15(1, 1, 4)); txt(6, 174, "B:ARCADE CABINETS   A:TALK", RGB15(31, 26, 10), 1); }
#else
        if (room == 1) { char s[48], n[8]; strcpy(s, "A:RING B:TACKLE X:PRODUCE "); itoa_(caught3, n); strcat(s, n); rect(2, 178, 252, 12, RGB15(1, 1, 4)); txt(6, 180, s, RGB15(26, 26, 31), 1); }
        else if (room == 11) { rect(2, 178, 252, 12, RGB15(1, 1, 4)); txt(6, 180, "B:ARCADE CABINETS   A:TALK", RGB15(31, 26, 10), 1); }
#endif
    }
    if (phone_t > 0 && !dialog_active()) {
        phone_t--;
#ifdef STORE_DS_GL
        rect(2, 62, 252, 62, RGB15(2, 2, 6)); rect(3, 63, 250, 10, RGB15(4, 8, 22)); char tt[40]; strcpy(tt, "PHONE: "); strncat(tt, phone_from, 15); tt[22] = 0; txt(8, 65, tt, RGB15(31, 31, 31), 1); wrap_text(8, 78, phone_msg, 29, RGB15(26, 28, 31));
#else
        rect(126, 52, 126, 56, RGB15(2, 2, 6)); rect(127, 53, 124, 10, RGB15(4, 8, 22)); char tt[40]; strcpy(tt, "PHONE: "); strncat(tt, phone_from, 15); tt[22] = 0; txt(132, 55, tt, RGB15(31, 31, 31), 1); wrap_text(132, 68, phone_msg, 15, RGB15(26, 28, 31));
#endif
    }
    if (dialog_active())
    {
        Q *q = &dq[dq_h]; int nl = ((int)strlen(q->text) + 28) / 29 + (q->nopt ? q->nopt : 0);
#ifdef STORE_DS_GL
        int y0 = 190 - 10 - nl * 10; if (y0 < 54) y0 = 54; rect(4, y0 - 8, 248, 192 - y0 + 4, RGB15(1, 1, 5)); rect(5, y0 - 7, 246, 10, RGB15(6, 6, 16)); txt(10, y0 - 6, q->who, RGB15(31, 28, 6), 1);
        int y = wrap_text(10, y0 + 6, q->text, 29, RGB15(31, 31, 31));
        for (int k = 0; k < q->nopt; k++) { char s[40]; strcpy(s, k == dsel ? "> " : "  "); strncat(s, q->opt[k], 25); s[27] = 0; txt(16, y, s, k == dsel ? RGB15(31, 28, 6) : RGB15(20, 20, 24), 1); y += 10; }
        if (!q->nopt && ((frames >> 4) & 1)) txt(236, 178, "v", RGB15(31, 31, 31), 1);
#else
        int y0 = 176 - 10 - nl * 10; if (y0 < 44) y0 = 44; rect(4, y0 - 8, 248, 184 - y0 + 8, RGB15(1, 1, 5)); rect(5, y0 - 7, 246, 10, RGB15(6, 6, 16)); txt(10, y0 - 6, q->who, RGB15(31, 28, 6), 1);
        int y = wrap_text(10, y0 + 6, q->text, 29, RGB15(31, 31, 31));
        for (int k = 0; k < q->nopt; k++) { char s[40]; strcpy(s, k == dsel ? "> " : "  "); strncat(s, q->opt[k], 25); s[27] = 0; txt(16, y, s, k == dsel ? RGB15(31, 28, 6) : RGB15(20, 20, 24), 1); y += 10; }
        if (!q->nopt && ((frames >> 4) & 1)) txt(236, 172, "v", RGB15(31, 31, 31), 1);
#endif
    }
}
static void draw_card(void)
{
    for (int i = 0; i < SW * SH; i++) fb[i] = TOPIX(RGB15(1, 1, 2)); int n = card_n > 13 ? 13 : card_n; int y = 56;
    if (n > 0) { char s[16]; strcpy(s, "CHAPTER "); itoa_(n, s + 8); txt_c(SW / 2, 26, s, RGB15(22, 20, 14), 2); }
    char buf[48]; const char *p = CH_TITLE[n]; while (*p) { int i = 0; while (*p && *p != '|') buf[i++] = *p++; buf[i] = 0; if (*p == '|') p++; txt_c(SW / 2, y, buf, RGB15(31, 30, 24), 2); y += 20; }
    y += 10; p = CH_QUOTE[n]; while (*p) { int i = 0; while (*p && *p != '|') buf[i++] = *p++; buf[i] = 0; if (*p == '|') p++; txt_c(SW / 2, y, buf, RGB15(29, 6, 6), 1); y += 11; }
    if (n == 0) { txt_c(SW / 2, 166, "NOTAREAL GAME STUDIO 2026", RGB15(14, 14, 16), 1); }
    txt_c(SW / 2, 180, "A: SKIP", RGB15(18, 18, 22), 1);
}
static void draw_end(void)
{
    for (int i = 0; i < SW * SH; i++) fb[i] = TOPIX(RGB15(0, 0, 1)); const char *ttl = fl_end == 1 ? "THE THRONE" : fl_end == 2 ? "THE SYMBOLIC" : "THE REAL"; const char *sub = fl_end == 1 ? "A FACE FOR THE SET. YOU WERE IT" : fl_end == 2 ? "YOU WROTE THE LAW. YOU ARE FREE." : "YOU TORE DOWN THE SET. WHO NOW?";
    int y = 128 - end_t / 2; if (y < 44) y = 44; txt_c(SW / 2, 6, "CONVENIENCE", RGB15(31, 30, 24), 2); txt_c(SW / 2, 24, "STORE DS", RGB15(31, 30, 24), 2); txt_c(SW / 2, y, ttl, RGB15(29, 6, 6), 2); txt_c(SW / 2, y + 24, sub, RGB15(22, 22, 26), 1);
    txt_c(SW / 2, y + 44, "THE SHOW NEVER ENDS", RGB15(14, 14, 18), 1); txt_c(SW / 2, y + 60, "NOTAREAL GAME STUDIO 2026", RGB15(14, 14, 16), 1); if (end_t > 240 && ((frames >> 4) & 1)) txt_c(SW / 2, 172, "PRESS START TO KEEP PLAYING", RGB15(31, 31, 31), 1);
}
static void shd_c(int x, int y, const char *t, u16 c, int sc) { txt_c(x + sc, y + sc, t, RGB15(1, 1, 2), sc); txt_c(x, y, t, c, sc); }
static void draw_title(void)
{
    int d = door_for_fac(1); float dx = d >= 0 ? (doors[d].x + 0.5f) * CS : (SPOT_START_X + 0.5f) * CS, dz = d >= 0 ? (doors[d].y + 1.0f) * CS : (SPOT_START_Y + 0.5f) * CS;
    float a = frames * 0.004f; cam_yaw = 3.14159f + f_sin(a) * 0.35f; p_x = dx + 9 * f_sin(a); p_z = dz + 14.0f; game_min = 18 * 60 + 40; title_mode = 1; render_world2(); title_mode = 0;
#ifndef STORE_DS_GL   /* DS hardware-3D build: the title is the live 3D storefront; the lower-screen panel carries the menu */
    shd_c(SW / 2, 14, "CONVENIENCE", RGB15(31, 30, 24), 2); shd_c(SW / 2, 34, "STORE DS", RGB15(31, 30, 24), 3); shd_c(SW / 2, 66, "THE SHOW NEVER ENDS", RGB15(31, 8, 8), 1);
    shd_c(SW / 2, 80, "LAKEWOOD, WA", RGB15(24, 28, 31), 1);
    shd_c(SW / 2, 96, "GAME BOY STORY - 64 LOOK", RGB15(20, 22, 26), 1);
    if ((frames >> 5) & 1) txt_c(SW / 2, 148, have_save ? "START: CONTINUE" : "PRESS START", RGB15(31, 31, 31), 1); if (have_save) txt_c(SW / 2, 162, "B: NEW GAME", RGB15(24, 24, 28), 1); txt_c(SW / 2, 178, "NOTAREAL GAME STUDIO 2026", RGB15(14, 14, 16), 1);
#else
    (void)shd_c;
#endif
}
static void draw_pause(void)
{
    rect(10, 28, 236, 150, RGB15(1, 1, 5)); rect(10, 28, 236, 1, RGB15(30, 24, 8));
    txt_c(SW / 2, 32, "PAUSED", RGB15(31, 30, 24), 2);
    static const char *NM[PAUSE_N] = { "RESUME", "SAVE GAME", "EXIT TO TITLE" };
    static const char *SB[PAUSE_N] = { "BACK TO PLAY", "KEEP YOUR STATE", "SAVES, THEN TITLE" };
    for (int i = 0; i < PAUSE_N; i++)
    {   int y = PM_Y + i * PM_STEP; int on = pause_sel == i;
        rect(PM_X, y, PM_W, PM_H, on ? RGB15(30, 22, 8) : RGB15(8, 9, 16)); rect(PM_X + 1, y + 1, PM_W - 2, PM_H - 2, on ? RGB15(22, 14, 6) : RGB15(4, 5, 10));
        txt(PM_X + 6, y + 4, on ? ">" : " ", RGB15(31, 28, 10), 1);
        txt(PM_X + 16, y + 4, NM[i], on ? RGB15(31, 30, 22) : RGB15(26, 26, 30), 1);
        txt(PM_X + 16, y + 15, SB[i], on ? RGB15(26, 22, 16) : RGB15(14, 15, 20), 1);
    }
    if (pause_msg_t > 0) txt_c(SW / 2, 158, pause_msg, RGB15(12, 31, 12), 1);
    else txt_c(SW / 2, 158, "D-PAD: PICK   A: OK   START: RESUME", RGB15(22, 24, 30), 1);
    txt_c(SW / 2, 168, "A USE B HIT X VIEW R CAR L RUN", RGB15(16, 18, 24), 1);
}
static void new_game_start(void)
{
    gs_state = GS_PLAY; cur_beat = 0; cash = 0; health = 100; shop_rep = 0; mh_day = -1; wanted = 0; crime_clock = 0; busted_clock = 0; caught3 = 0; fl_end = 0;
    if (in_car >= 0) { cars[in_car].driver = -1; cars[in_car].speed = 0; in_car = -1; }
    room = -1; room_door = -1; enter_t = 0; sc_cur = 0; dq_n = 0; card_t = 0; pause_t = 0; pause_msg_t = 0; pause_sel = 0;
    game_min = 9 * 60 + 4; p_x = (SPOT_START_X + 0.5f) * CS; p_z = (SPOT_START_Y + 0.5f) * CS; p_yaw = 3.14159f; cam_yaw = 3.14159f; start_script(SC_intro);
}

/* ================= music ================= */
static void mus_pick(void)
{
    int song = 1;
    if (gs_state == GS_TITLE || gs_state == GS_END) song = 0;
    else if (wanted > 0) song = 4;
    else if (room == 2 || room == 3) song = 2;
    else if (night_f > 0.5f) song = 3;
    h_mus_song(song);
}
/* ================= main loop ================= */
static void update(unsigned kd, unsigned kh, int sx, int sy)
{
    frames++; if (msg_t > 0) msg_t--; if (banner_t > 0) banner_t--; if (pause_msg_t > 0) pause_msg_t--; mus_pick();
    if (gs_state == GS_TITLE && have_save && (kd & K_START)) { continue_game(); return; }   /* Continue: the saved chapter, clock, cash, health, position and room */
    if (gs_state == GS_TITLE)
    {   if (kd & (K_KICK | K_RELOAD)) { if (have_save) save_erase(); new_game_start(); }   /* A or B: NEW GAME (B erases the old save) */
        else if (kd & K_START) new_game_start();
        return;
    }
    if (gs_state == GS_CARD) { card_t++; if (card_t > 300 || (card_t > 30 && (kd & (K_KICK | K_START)))) { gs_state = GS_PLAY; card_t = 0; } return; }
    if (gs_state == GS_END) { end_t++; if (end_t > 240 && (kd & K_START)) { gs_state = GS_PLAY; cur_beat = NBEATS; } return; }
    if (pause_t) { pause_input(kd); return; }
    if ((kd & K_START) && !dialog_active() && !sc_cur) { pause_t = 1; pause_sel = 0; pause_msg_t = 0; pause_age = 0; pause_tap = -1; h_blip(700, 0); return; }
    game_min += MIN_PER_SEC / 60.0f; if (game_min >= 1440) { game_min -= 1440; game_day++; }
#ifdef STORE_DS_GL
    unsigned u0 = G_TNOW();
#endif
    { int had = dialog_active(); dialog_input(kd, kh); if (had) kd &= ~(unsigned)(K_KICK | K_USE | K_START | K_RELOAD); }
#ifdef STORE_DS_GL
    dbg_pt_dlg = (unsigned short)(G_TNOW() - u0); u0 = G_TNOW();
#endif
    if (room >= 0) interior_update(kd, kh, sx, sy); else outside_update(kd, kh, sx, sy);
#ifdef STORE_DS_GL
    dbg_pt_out = (unsigned short)(G_TNOW() - u0); u0 = G_TNOW();
#endif
    if (room < 0) world_update();
#ifdef STORE_DS_GL
    dbg_pt_wld = (unsigned short)(G_TNOW() - u0); u0 = G_TNOW();
#endif
    story_update(kd);
#ifdef STORE_DS_GL
    dbg_pt_sto = (unsigned short)(G_TNOW() - u0);
#endif
}
static void render(void)
{
    if (gs_state == GS_TITLE) { draw_title(); return; }
#ifdef STORE_DS_GL
    /* story cards and the ending are bottom-screen text: keep the 3D screen dark instead of a stale frame */
    if (gs_state == GS_CARD || gs_state == GS_END) { glClearColor(0, 0, 1, 31); gl_polyfmt(31); }
#endif
    if (gs_state == GS_CARD) { draw_card(); return; }
    if (gs_state == GS_END) { draw_end(); return; }
    if (room >= 0) render_room(); else render_world2();
    hud(); if (pause_t) draw_pause();
}
static void store_run(void)
{
    world_init_actors(); rng_s = 12345u; p_x = (SPOT_START_X + 0.5f) * CS; p_z = (SPOT_START_Y + 0.5f) * CS; p_yaw = 3.14159f; cam_yaw = 3.14159f; gs_state = GS_TITLE; cur_beat = 0; save_probe(); h_start();
    for (;;)
    {
        fb = h_frame(); int steps = h_steps(), sx = 0, sy = 0; unsigned kh = h_keys(); h_stick(&sx, &sy); unsigned kd = kh & ~st_prev; st_prev = kh;
        if (ds_hook(kd, kh, &steps)) { h_present(fb); continue; }
#ifdef STORE_DS_GL
        unsigned q0 = G_TNOW();
#endif
        for (int s = 0; s < steps; s++) update(s == 0 ? kd : 0, kh, sx, sy);
#ifdef STORE_DS_GL
        dbg_pt_upd = (unsigned short)(G_TNOW() - q0); q0 = G_TNOW();
#endif
        render();
#ifdef STORE_DS_GL
        dbg_pt_ren = (unsigned short)(G_TNOW() - q0); q0 = G_TNOW();
#endif
        h_present(fb);
#ifdef STORE_DS_GL
        dbg_pt_pres = (unsigned short)(G_TNOW() - q0);
#endif
    }
}
