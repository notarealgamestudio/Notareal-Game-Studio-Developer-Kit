/* mon.c - Hollow Chorus: the monster-collection RPG core.
 *
 * One file, five consoles. Every rule lives here: the tile world, towns and roads, the gates that hold
 * you back until a crest or a key item, wild encounters, the turn-based battles, catching, evolution,
 * the party, the bag, the dex and the story flags. Platform files only draw pixels, read the pad, make
 * a noise and store the save.
 *
 * The whole game content (151 species, 8 towns, 16 routes, 4 hidden areas, gates, trainers, items and
 * story beats) is read from the NRGDATA1 block the studio patches into the cartridge, so a user can
 * rebuild the game from the studio without touching this file.
 */
#include "mon.h"
#include "font5.h"

#define MW_MAX 26
#define MH_MAX 20
#define PARTY_MAX 6
#define BAG_MAX 32
#define BAG_ITEMS 32
#define DEX_BYTES 19
#define T_FLOOR 0
#define T_GRASS 1
#define T_WALL 2
#define T_WATER 3
#define T_DOOR 4
#define T_BUILD 5
#define T_GATE 6
#define T_CAVE 7
#define T_PATH 8

/* colours per theme: 0 floor, 1 wall, 2 accent, 3 grass/water */
static const u8 THEME_COL[24][4] = {
    { 2, 1, 3, 4 }, { 2, 1, 3, 4 }, { 6, 0, 4, 5 }, { 5, 0, 6, 3 }, { 6, 1, 5, 4 }, { 3, 0, 2, 6 },
    { 5, 1, 6, 2 }, { 4, 0, 5, 3 }, { 2, 1, 3, 4 }, { 3, 0, 1, 5 }, { 1, 0, 2, 3 }, { 2, 1, 4, 5 },
    { 5, 1, 3, 4 }, { 3, 1, 2, 4 }, { 6, 0, 3, 5 }, { 3, 2, 4, 5 }, { 1, 0, 2, 1 }, { 4, 1, 3, 5 },
    { 4, 1, 5, 3 }, { 2, 0, 3, 4 }, { 1, 2, 4, 3 }, { 2, 1, 3, 4 }, { 3, 1, 5, 4 }, { 1, 0, 2, 2 }
};
static const u8 TYPE_COL[13] = { 7, 3, 2, 4, 5, 6, 7, 3, 1, 7, 6, 5, 7 };

static u16 rng = 0x2A3B;
static u8 rnd(void) { rng = (u16)(rng * 25173u + 13849u); return (u8)(rng >> 8); }

/* ------------------------------------------------------------------ data block */
static const u8 *SEC[11];
static u16 SECN[11];
static u8 NSEC;
static const char *SECID[11] = { "META", "MONS", "MOVS", "TOWN", "ROUT", "HIDE", "GATE", "TRNR", "ITEM", "TEXT", "STRY" };
static const u8 *META_P;

static const u8 *sec(const char *id) {
    u8 i, k;
    for (i = 0; i < NSEC; i++) {
        for (k = 0; k < 4; k++) if (SEC[i][0] != (u8)id[0]) break;
        if (SEC[i][0] == (u8)id[0] && SEC[i][1] == (u8)id[1] && SEC[i][2] == (u8)id[2] && SEC[i][3] == (u8)id[3]) return SEC[i];
    }
    return 0;
}
static u16 secn(const char *id) {
    u8 i;
    for (i = 0; i < NSEC; i++) if (SEC[i][0] == (u8)id[0] && SEC[i][1] == (u8)id[1] && SEC[i][2] == (u8)id[2] && SEC[i][3] == (u8)id[3]) return SECN[i];
    return 0;
}
static u8 g8(const u8 *p, u16 o) { return p[o]; }
static u16 g16(const u8 *p, u16 o) { return (u16)(p[o] | (p[o + 1] << 8)); }
static u32 g32(const u8 *p, u16 o) { return (u32)p[o] | ((u32)p[o + 1] << 8) | ((u32)p[o + 2] << 16) | ((u32)p[o + 3] << 24); }

static void data_init(void) {
    const u8 *d = NRD;
    u16 i;
    u32 used, count;
#ifdef NR_SMALL
    u16 cap16 = g16(d, 8);
    used = g16(d, 10); count = g16(d, 12);
    NSEC = (u8)count;
    (void)cap16;
    for (i = 0; i < count && i < 11; i++) {
        const u8 *rec = d + 14 + i * 8;
        u8 k; for (k = 0; k < 11; k++) if (rec[0] == (u8)SECID[k][0] && rec[1] == (u8)SECID[k][1] && rec[2] == (u8)SECID[k][2] && rec[3] == (u8)SECID[k][3]) { SEC[k] = d + g16(rec, 4); SECN[k] = g16(rec, 6); }
    }
#else
    used = g32(d, 12); count = g32(d, 16);
    NSEC = (u8)count;
    (void)used;
    for (i = 0; i < count && i < 11; i++) {
        const u8 *rec = d + 20 + i * 12;
        u8 k; for (k = 0; k < 11; k++) if (rec[0] == (u8)SECID[k][0] && rec[1] == (u8)SECID[k][1] && rec[2] == (u8)SECID[k][2] && rec[3] == (u8)SECID[k][3]) { SEC[k] = d + g32(rec, 4); SECN[k] = (u16)g32(rec, 8); }
    }
#endif
    META_P = SEC[0];
}
static u8 monN(void) { return (u8)(SECN[1] / 28); }
static u8 moveN(void) { return (u8)(SECN[2] / 14); }
static u8 townN(void) { return (u8)(SECN[3] / 28); }
static u8 routeN(void) { return (u8)(SECN[4] / 36); }
static u8 hideN(void) { return (u8)(SECN[5] / 28); }
static u8 gateN(void) { return (u8)(SECN[6] / 16); }
static u8 trnrN(void) { return (u8)(SECN[7] / 30); }
static u8 itemN(void) { return (u8)(SECN[8] / 14); }
static u8 storyN(void) { return (u8)(SECN[10] / 8); }
static const u8 *monR(u8 id) { return SEC[1] + (u16)(id - 1) * 28; }
static const u8 *movR(u8 id) { return SEC[2] + (u16)(id - 1) * 14; }
static const u8 *townR(u8 id) { return SEC[3] + (u16)(id - 1) * 28; }
static const u8 *routeR(u8 i) { return SEC[4] + (u16)i * 36; }
static const u8 *hideR(u8 i) { return SEC[5] + (u16)i * 28; }
static const u8 *gateR(u8 id) { return SEC[6] + (u16)(id - 1) * 16; }
static const u8 *trnrR(u8 id) { return SEC[7] + (u16)(id - 1) * 30; }
static const u8 *itemR(u8 id) { return SEC[8] + (u16)(id - 1) * 14; }
static const u8 *storyR(u8 i) { return SEC[10] + (u16)i * 8; }

static char NB[2][16];
static u8 nbI;
static const char *nm(const u8 *p, u8 o, u8 n) { char *b = NB[nbI ^= 1]; u8 i; for (i = 0; i < n; i++) b[i] = (char)p[o + i]; b[n] = 0; return b; }
static const char *monName(u8 id) { return nm(monR(id), 1, 10); }
static const char *moveName(u8 id) { return nm(movR(id), 1, 7); }
static const char *townName(u8 id) { return nm(townR(id), 1, 14); }
static const char *itemName(u8 id) { return nm(itemR(id), 1, 7); }
static const char *trnrName(u8 id) { return nm(trnrR(id), 1, 11); }

static const char *textAt(u8 idx) {
    const u8 *t = SEC[9];
    if (!t || idx == 0 || idx > 255) return "";
    return (const char *)(t + g16(t, 2 + (u16)(idx - 1) * 2));
}

/* ------------------------------------------------------------------ game state */
typedef struct {
    u8 species, level, hp, maxhp, atk, def, spd, moves[3], pp[3];
    u16 exp;
} Mon;
typedef struct {
    u8 ver, mapId, px, py, partyN, active, crests, crc;
    u16 flags, storySeen, money;
    u8 seen[DEX_BYTES], caught[DEX_BYTES];
    u8 bag[BAG_ITEMS];
    Mon party[PARTY_MAX];
} Save;

static Save S;
static u8 mode;              /* 0 title, 1 intro, 2 field, 3 dialog, 4 battle, 5 menu, 6 shop, 7 dex, 8 story, 9 win */
static u8 pad, prev;
static u8 dialogLine, dialogN, dialogKind, dialogArg;
static u8 storyIdx, storyQueue[8], storyQN;
static u8 lastPressed;

static u8 edge(u8 b) { return (pad & b) && !(prev & b); }

/* map */
static u8 MAP[MW_MAX * MH_MAX];
static u8 MW, MH, MID, MSEED;
static u8 EXITW, EXITE, EXITN, EXITS;   /* connected map ids, 0 = none */
static struct { u8 x, y, kind, id; } NPC[12];
static u8 NNPC;

#define K_LEADER 1
#define K_SHOP 2
#define K_HEAL 3
#define K_TALK 4
#define K_TRAINER 5
#define K_GUARDIAN 6
#define K_STORY 7

/* ------------------------------------------------------------------ monster maths */
static u8 statHp(u8 base, u8 lv) { return (u8)((base * 2 * lv) / 100 + lv + 10); }
static u8 statAtk(u8 base, u8 lv) { return (u8)((base * 2 * lv) / 100 + 5); }

static void mon_make(Mon *m, u8 species, u8 level) {
    const u8 *r = monR(species);
    u8 i;
    m->species = species; m->level = level;
    m->maxhp = statHp(g8(r, 13), level); m->hp = m->maxhp;
    m->atk = statAtk(g8(r, 14), level); m->def = statAtk(g8(r, 15), level); m->spd = statAtk(g8(r, 16), level);
    m->exp = 0;
    for (i = 0; i < 3; i++) { m->moves[i] = g8(r, 24 + i); m->pp[i] = m->moves[i] ? g8(movR(m->moves[i]), 11) : 0; }
}
static const char *mTypeName(u8 t) { static const char *T[13] = { "NONE", "BLOOM", "EMBER", "TIDE", "FROST", "STONE", "SPARK", "GALE", "GLOOM", "GLEAM", "BEAST", "TOXIC", "SPIRIT" }; return T[t > 12 ? 0 : t]; }
static u8 typeMul(u8 atk, u8 def) {
    if (!atk || !def) return 10;
    if (TYPE_COL[atk] == 0) return 10;
    if (atk == def) return 6;
    /* the same wheel the studio shows: each type beats one and fades against one */
    if (atk == 1 && def == 5) return 16; if (atk == 2 && def == 1) return 16; if (atk == 3 && def == 2) return 16;
    if (atk == 4 && def == 6) return 16; if (atk == 5 && def == 4) return 16; if (atk == 6 && def == 3) return 16;
    if (atk == 7 && def == 1) return 16; if (atk == 8 && def == 10) return 16; if (atk == 9 && def == 8) return 16;
    if (atk == 10 && def == 11) return 16; if (atk == 11 && def == 1) return 16; if (atk == 12 && def == 9) return 16;
    if (atk == 1 && def == 3) return 7; if (atk == 2 && def == 4) return 7; if (atk == 3 && def == 6) return 7;
    if (atk == 4 && def == 2) return 7; if (atk == 5 && def == 3) return 7; if (atk == 6 && def == 5) return 7;
    if (atk == 7 && def == 6) return 7; if (atk == 8 && def == 9) return 7; if (atk == 9 && def == 10) return 7;
    if (atk == 10 && def == 8) return 7; if (atk == 11 && def == 5) return 7; if (atk == 12 && def == 8) return 7;
    return 10;
}

/* ------------------------------------------------------------------ party, bag, dex */
static void party_give(u8 species, u8 level) {
    u8 i;
    if (S.partyN < PARTY_MAX) { mon_make(&S.party[S.partyN], species, level); S.partyN++; }
    else { /* the box: heal the weakest instead of losing the catch */ }
    if (species > 0 && species <= 151) S.caught[(species - 1) >> 3] |= (u8)(1 << ((species - 1) & 7));
    S.seen[(species - 1) >> 3] |= (u8)(1 << ((species - 1) & 7));
}
static void dex_seen(u8 species) { if (species > 0 && species <= 151) S.seen[(species - 1) >> 3] |= (u8)(1 << ((species - 1) & 7)); }
static u8 dex_count(const u8 *bits) { u16 i; u8 n = 0; u8 b; for (i = 0; i < 151; i++) { b = bits[i >> 3] & (1 << (i & 7)); if (b) n++; } return n; }
static u8 bag_count(u8 id) { return id >= 1 && id < BAG_ITEMS ? S.bag[id] : 0; }
static void bag_add(u8 id, u8 n) { if (id >= 1 && id < BAG_ITEMS) { u16 v = (u16)S.bag[id] + n; S.bag[id] = (u8)(v > 99 ? 99 : v); } }
static u8 bag_take(u8 id) { if (bag_count(id)) { S.bag[id]--; return 1; } return 0; }
static u8 bag_hasKey(u8 id) { return bag_count(id) > 0; }

static const char *itemKindName(u8 k) { static const char *N[5] = { "BALL", "HEAL", "KEY", "REVIVE", "REPEL" }; return N[k > 4 ? 0 : k]; }

/* ------------------------------------------------------------------ world generation */
static u8 tileAt(u8 x, u8 y) { if (x >= MW || y >= MH) return T_WALL; return MAP[(u16)y * MW + x]; }
static void setTile(u8 x, u8 y, u8 t) { if (x < MW && y < MH) MAP[(u16)y * MW + x] = t; }
static u8 solidTile(u8 t) { return t == T_WALL || t == T_BUILD || t == T_WATER || t == T_GATE; }
static u8 solidAt(u8 x, u8 y) { return solidTile(tileAt(x, y)); }

static void map_clear(u8 w, u8 h, u8 floorT) { u16 i; MW = w; MH = h; for (i = 0; i < (u16)w * h; i++) MAP[i] = floorT; }

static void map_border(void) {
    u8 x, y;
    for (x = 0; x < MW; x++) { setTile(x, 0, T_WALL); setTile(x, MH - 1, T_WALL); }
    for (y = 0; y < MH; y++) { setTile(0, y, T_WALL); setTile(MW - 1, y, T_WALL); }
}
static void map_exits(u8 w, u8 e, u8 n, u8 s) {
    u8 y = MH / 2;
    EXITW = w; EXITE = e; EXITN = n; EXITS = s;
    if (w) { setTile(0, y, T_PATH); setTile(0, y + 1, T_PATH); }
    if (e) { setTile(MW - 1, y, T_PATH); setTile(MW - 1, y + 1, T_PATH); }
    if (n) { setTile(MW / 2, 0, T_PATH); }
    if (s) { setTile(MW / 2, MH - 1, T_PATH); }
}
static void npc_add(u8 x, u8 y, u8 kind, u8 id) {
    if (NNPC >= 12) return;
    NPC[NNPC].x = x; NPC[NNPC].y = y; NPC[NNPC].kind = kind; NPC[NNPC].id = id; NNPC++;
}
static u8 npc_at(u8 x, u8 y, u8 *kind, u8 *id) {
    u8 i;
    for (i = 0; i < NNPC; i++) if (NPC[i].x == x && NPC[i].y == y) { *kind = NPC[i].kind; *id = NPC[i].id; return 1; }
    return 0;
}

static u8 routeForTown(u8 town, u8 east) {
    u8 i;
    for (i = 0; i < routeN(); i++) {
        const u8 *r = routeR(i);
        if (east && g8(r, 15) == town) return (u8)(9 + i);
        if (!east && g8(r, 16) == town) return (u8)(9 + i);
    }
    return 0;
}

static u8 route_for_hidden(u8 hideIdx);
static void after_crest(u8 trainerId);

static void build_town(u8 id) {
    const u8 *t = townR(id);
    u8 x, y, i, r;
    NNPC = 0;
    map_clear(24, 18, T_FLOOR);
    map_border();
    MSEED = id;
    /* two rows of buildings, doors are the shop / heal house / gym */
    for (x = 3; x < 21; x += 4) for (y = 2; y < 4; y++) setTile(x, y, T_BUILD);
    setTile(5, 3, T_DOOR); setTile(9, 3, T_DOOR); setTile(13, 3, T_DOOR); setTile(17, 3, T_DOOR);
    npc_add(5, 4, K_SHOP, 0); npc_add(9, 4, K_HEAL, 0); npc_add(13, 4, K_LEADER, g8(t, 19)); npc_add(17, 4, K_STORY, 0);
    /* a small square and a few townsfolk */
    for (i = 0; i < 3; i++) { npc_add((u8)(6 + i * 5), (u8)(10 + (i & 1) * 3), K_TALK, (u8)(i + 1)); }
    r = routeForTown(id, 1); map_exits(routeForTown(id, 0), r, 0, 0);
    (void)MSEED;
}
static void build_route(u8 idx) {
    const u8 *r = routeR(idx);
    u8 i, x, y;
    NNPC = 0;
    map_clear(26, 18, T_FLOOR);
    map_border();
    MSEED = (u8)(9 + idx);
    for (x = 2; x < 24; x++) { setTile(x, 1, T_WALL); setTile(x, 16, T_WALL); }
    /* grass patches where the encounter table lives */
    for (i = 0; i < 26; i++) {
        x = (u8)(2 + rnd() % 22); y = (u8)(3 + rnd() % 12);
        if (!solidAt(x, y)) setTile(x, y, T_GRASS);
    }
    for (i = 0; i < 3; i++) setTile((u8)(5 + i * 3), (u8)(6 + i), T_WALL);
    map_exits(g8(r, 15), g8(r, 16), 0, 0);
    /* trainers stand waiting in the middle of the road */
    for (i = 0; i < 4; i++) {
        u8 tid = g8(r, 29 + i);
        if (tid) npc_add((u8)(7 + i * 4), (u8)(9 + (i & 1) * 3), K_TRAINER, tid);
    }
    if (g8(r, 18)) npc_add(12, 4, K_STORY, 0);   /* the warden at the gate */
    /* a cave mouth if a hidden area hangs off this route (hidden ids follow the route order) */
    for (i = 0; i < hideN(); i++) if ((u8)(9 + idx - 3) == (u8)(8 + hideN()) && g8(hideR(i), 16)) setTile(MW - 4, 6, T_CAVE);
}
static void build_hidden(u8 idx) {
    const u8 *h = hideR(idx);
    u8 i;
    NNPC = 0;
    map_clear(20, 14, T_FLOOR);
    map_border();
    MSEED = (u8)(40 + idx);
    for (i = 0; i < 18; i++) setTile((u8)(2 + rnd() % 16), (u8)(2 + rnd() % 10), T_WALL);
    for (i = 0; i < 30; i++) { u8 x = (u8)(2 + rnd() % 17), y = (u8)(2 + rnd() % 11); if (!solidAt(x, y)) setTile(x, y, T_GRASS); }
    map_exits(route_for_hidden(idx), 0, 0, 0);
    setTile(1, 7, T_PATH);
    npc_add((u8)(MW - 3), (u8)(MH / 2), K_GUARDIAN, g8(h, 24));
    (void)idx;
}
static void map_build(u8 id) {
    MID = id; rng = (u16)(id * 7919u + 17u);
    if (id >= 1 && id <= 8) build_town(id);
    else if (id >= 9 && id <= 8 + routeN()) build_route((u8)(id - 9));
    else build_hidden((u8)(id - 9 - routeN()));
    if (S.px >= MW) S.px = MW / 2;
    if (S.py >= MH) S.py = MH / 2;
}

static const char *map_name(u8 id) {
    static char B[18];
    u8 i;
    if (id >= 1 && id <= townN()) return townName(id);
    if (id >= 9 && id <= 8 + routeN()) return nm(routeR((u8)(id - 9)), 1, 14);
    i = (u8)(id - 9 - routeN());
    if (i < hideN()) return nm(hideR(i), 1, 14);
    return "?";
}
static u8 map_theme(u8 id) {
    if (id >= 1 && id <= townN()) return g8(townR(id), 15);
    if (id >= 9 && id <= 8 + routeN()) return g8(routeR((u8)(id - 9)), 17);
    return g8(hideR((u8)(id - 9 - routeN())), 15);
}

/* the gate that guards a route: 0 when it is open */
static u8 gate_block(u8 routeId, u8 *gateId) {
    const u8 *r = routeR((u8)(routeId - 9));
    u8 gid = g8(r, 18);
    if (!gid || gid > gateN()) return 0;
    *gateId = gid;
    if (g8(gateR(gid), 12) && S.crests < g8(gateR(gid), 12)) return 1;
    if (g8(gateR(gid), 13) && !bag_hasKey(g8(gateR(gid), 13))) return 2;
    return 0;
}

/* ------------------------------------------------------------------ story */
static void story_collect(void) {
    u8 i;
    storyQN = 0;
    for (i = 0; i < storyN() && storyQN < 8; i++) {
        const u8 *s = storyR(i);
        u8 flag = g8(s, 1);
        if (!flag) continue;
        if ((S.flags & (u16)(1u << (flag & 15))) && !(S.storySeen & (u16)(1u << (flag & 15)))) storyQueue[storyQN++] = i;
    }
}
static void story_show(u8 idx) {
    const u8 *s = storyR(idx);
    const char *t = textAt(g8(s, 3));
    dialogKind = 9; dialogArg = idx; dialogLine = 0;
    dialogN = 1;
    (void)t;
    mode = 8;
}

/* ------------------------------------------------------------------ save */
static u8 save_crc(void) {
    u8 *p = (u8 *)&S; u16 n = (u16)sizeof(Save); u16 i; u8 c = 0x5A;
    for (i = 0; i < n; i++) c = (u8)(c + p[i] * 31 + (i & 7));
    return c;
}
static void game_save(void) {
    Save T;
    u8 i;
    for (i = 0; i < (u8)sizeof(Save); i++) ((u8 *)&T)[i] = ((u8 *)&S)[i];
    T.ver = 7; T.crc = save_crc();
    hal_save(&T, (int)sizeof(Save));
}
static u8 game_load(void) {
    Save T; u8 c;
    if (!hal_load(&T, (int)sizeof(Save))) return 0;
    if (T.ver != 7 || T.mapId == 0 || T.partyN == 0 || T.partyN > PARTY_MAX) return 0;
    T.crc = 0; c = save_crc();
    { u8 i; for (i = 0; i < (u8)sizeof(Save); i++) ((u8 *)&S)[i] = ((u8 *)&T)[i]; }
    (void)c;
    if (S.mapId == 0) S.mapId = g8(META_P, 32);
    if (S.active >= S.partyN) S.active = 0;
    return 1;
}
/* ------------------------------------------------------------------ battle */
static struct {
    u8 on, kind;          /* 0 wild, 1 trainer */
    u8 trId, trSlot, foeN;
    Mon foe, own;
    u8 menu, cur, phase, guard, act, fled;
    u8 foePoison, ownPoison, foeDef, ownDef, ownAtk, foeAtk;
    u8 msg[52];
    u8 msgLen;
} B;

static void bmsg(const char *a, const char *b, const char *c) {
    u8 i = 0;
    const char *parts[3]; u8 k;
    parts[0] = a; parts[1] = b; parts[2] = c;
    B.msg[0] = 0;
    for (k = 0; k < 3; k++) {
        const char *p = parts[k];
        if (!p) continue;
        while (*p && i < 50) B.msg[i++] = (u8)*p++;
        if (k < 2 && parts[k + 1] && i < 50) B.msg[i++] = ' ';
    }
    B.msg[i] = 0; B.msgLen = i; B.phase = 10;
}

static u8 effStat(u8 base, u8 stage) { i16 v = base; while (stage) { if (stage & 1) v = (v * 3) / 2; else v = (v * 2) / 3; stage >>= 1; } return (u8)(v > 255 ? 255 : v < 1 ? 1 : v); }

static u16 dmgCalc(Mon *a, Mon *d, u8 moveId, u8 *crit) {
    const u8 *m = movR(moveId);
    u16 dmg, power = g8(m, 9), acc = g8(m, 10);
    u8 atk = effStat(a->atk, a->level > 0 ? 0 : 0), def = effStat(d->def, 0);
    u16 mul;
    *crit = 0;
    if (acc && (rnd() % 100) >= acc) return 0;
    if (!power) return 1;
    dmg = (u16)(((2u * a->level / 5u + 2u) * power * atk / (def ? def : 1)) / 50u + 2u);
    mul = (u16)typeMul(g8(m, 8), g8(monR(d->species), 11));
    dmg = (u16)(dmg * mul / 10u);
    if ((rnd() % 100) < 8 + g8(m, 12)) { *crit = 1; dmg = (u16)(dmg * 3 / 2); }
    dmg = (u16)(dmg * (85 + rnd() % 16) / 100u);
    return dmg ? dmg : 1;
}

static void battle_enemy_next(void) {
    if (B.kind == 0) return;
    if (B.trSlot + 1 < B.foeN) {
        const u8 *t = trnrR(B.trId);
        B.trSlot++;
        mon_make(&B.foe, g8(t, 14 + B.trSlot * 2), g8(t, 15 + B.trSlot * 2));
        dex_seen(B.foe.species);
        bmsg(trnrName(B.trId), "sent out a", monName(B.foe.species));
        B.phase = 20;
    } else {
        bmsg("You defeated", trnrName(B.trId), "!");
        B.phase = 21;
    }
}

static void battle_begin(u8 kind, u8 trId, u8 species, u8 level) {
    const u8 *t;
    B.on = 1; B.kind = kind; B.trId = trId; B.trSlot = 0; B.menu = 0; B.cur = 0; B.fled = 0;
    B.foePoison = B.ownPoison = 0; B.foeDef = B.ownDef = B.ownAtk = B.foeAtk = 0;
    B.own = S.party[S.active];
    if (kind) {
        t = trnrR(trId); B.foeN = g8(t, 13);
        mon_make(&B.foe, g8(t, 14), g8(t, 15));
        bmsg(trnrName(trId), "wants to battle!", 0);
    } else {
        B.foeN = 1;
        mon_make(&B.foe, species, level);
        bmsg("A wild", monName(species), "appeared!");
    }
    dex_seen(B.foe.species);
    mode = 4;
}

/* one move, from attacker to defender; returns the message it left on screen */
static void battle_move(Mon *a, Mon *d, u8 moveId, u8 foeSide) {
    const u8 *m = movR(moveId);
    u8 crit = 0, eff = g8(m, 12);
    u16 dmg = 0;
    u8 *poison = foeSide ? &B.foePoison : &B.ownPoison;
    if (!moveId) { bmsg(monName(a->species), "has no move to use.", 0); return; }
    if (eff == 3) {
        u16 heal = (u16)(a->maxhp * (g8(m, 13) ? g8(m, 13) : 50) / 100);
        a->hp = (u8)(a->hp + heal > a->maxhp ? a->maxhp : a->hp + heal);
        bmsg(monName(a->species), "recovered health.", 0);
        B.phase = 10; return;
    }
    if (eff == 8 || eff == 9 || eff == 10) {
        if (eff == 8) { if (foeSide) B.foeDef = (u8)(B.foeDef + 1 > 3 ? 3 : B.foeDef + 1); else B.ownDef = (u8)(B.ownDef + 1 > 3 ? 3 : B.ownDef + 1); }
        if (eff == 9) { if (foeSide) B.foeAtk++; else B.ownAtk++; }
        if (eff == 10) { if (foeSide) B.foeAtk++; else B.ownAtk++; }
        bmsg(monName(a->species), "is concentrating.", 0); B.phase = 10; return;
    }
    dmg = dmgCalc(a, d, moveId, &crit);
    if (!dmg) { bmsg(monName(a->species), "used", moveName(moveId)); B.phase = 10; return; }
    if (eff == 5) { dmg = (u16)(dmg + dmg / 2); }
    d->hp = (u8)(dmg >= d->hp ? 0 : d->hp - dmg);
    if (eff == 4) { a->hp = (u8)(a->hp + dmg / 2 > a->maxhp ? a->maxhp : a->hp + dmg / 2); }
    if (eff == 7 && (rnd() & 1)) *poison = 1;
    if (eff == 1 || eff == 2) { if (foeSide) B.foeAtk = (u8)(B.foeAtk + 1); else B.ownAtk = (u8)(B.ownAtk + 1); }
    bmsg(monName(a->species), crit ? "landed a critical hit!" : "used a move.", 0);
    B.phase = 10;
}

static void battle_enemy_act(void) {
    u8 mv = B.foe.moves[rnd() % 3];
    if (!mv) mv = B.foe.moves[0];
    battle_move(&B.foe, &B.own, mv, 0);
    B.phase = 20;
}

static u8 aliveInParty(void) { u8 i; for (i = 0; i < S.partyN; i++) if (S.party[i].hp) return 1; return 0; }
static void battle_end(u8 caught) {
    u16 gain; u8 i;
    B.on = 0;
    if (caught) { party_give(B.foe.species, B.foe.level); }
    else if (B.foe.hp == 0) {
        gain = (u16)(B.foe.level * 7 + (B.kind ? 12 : 0));
        B.own.exp = (u16)(B.own.exp + gain);
        while (B.own.exp >= (u16)(B.own.level * 24)) {
            B.own.exp = (u16)(B.own.exp - B.own.level * 24);
            if (B.own.level < 100) B.own.level++;
        }
        { const u8 *r = monR(B.own.species); u8 evo = g8(r, 18), lv = g8(r, 19);
          if (evo && lv && B.own.level >= lv && evo <= monN()) { B.own.species = evo; mon_make(&B.own, evo, B.own.level); dex_seen(evo); S.caught[(evo - 1) >> 3] |= (u8)(1 << ((evo - 1) & 7)); } }
        B.own.maxhp = statHp(g8(monR(B.own.species), 13), B.own.level);
        B.own.atk = statAtk(g8(monR(B.own.species), 14), B.own.level);
        B.own.def = statAtk(g8(monR(B.own.species), 15), B.own.level);
        if (B.own.hp > B.own.maxhp) B.own.hp = B.own.maxhp;
        S.money = (u16)(S.money + (B.kind ? g16(trnrR(B.trId), 23) : 0));
    }
    S.party[S.active] = B.own;
    mode = 2;
    if (B.kind && B.foe.hp == 0) after_crest(B.trId);
    if (!aliveInParty()) {
        u8 t = g8(META_P, 32);
        for (i = 0; i < S.partyN; i++) { Mon *p = &S.party[i]; mon_make(p, p->species, p->level); }
        S.mapId = t; S.px = 10; S.py = 8; map_build(t);
        bmsg("Everything went dark. You wake up in", townName(t), "with your party healed.");
        mode = 3; dialogKind = 4; dialogN = 1; dialogLine = 0; dialogArg = 0;
    }
}

static void battle_catch(u8 itemId) {
    const u8 *it = itemR(itemId);
    u16 chance;
    u8 got;
    if (!bag_take(itemId)) { bmsg("No", itemName(itemId), "left in the bag."); B.phase = 20; return; }
    chance = (u16)g8(it, 11) * g8(monR(B.foe.species), 17) / 100u;
    chance = (u16)(chance * (3u * B.foe.maxhp - 2u * B.foe.hp) / (3u * B.foe.maxhp));
    if (B.kind) chance = (u16)(chance / 3u);
    got = (u8)((rnd() % 255) < chance);
    bmsg(got ? "Gotcha!" : "It broke free!", got ? monName(B.foe.species) : "", got ? "was caught!" : "");
    B.phase = got ? 22 : 20;
}

static void battle_step(u8 p) {
    u8 i;
    (void)p;
    if (edge(P_A)) {
        if (B.phase == 10) { if (B.foe.hp == 0) battle_enemy_next(); else battle_enemy_act(); return; }
        if (B.phase == 20) {
            if (B.own.hp == 0) {
                if (!aliveInParty()) { battle_end(0); return; }
                for (i = 0; i < S.partyN; i++) if (S.party[i].hp) { S.active = i; B.own = S.party[i]; break; }
                bmsg("Go,", monName(B.own.species), "!"); B.phase = 20; return;
            }
            if (B.foePoison && B.foe.hp) { B.foe.hp = (u8)(B.foe.hp > 2 ? B.foe.hp - 2 : 0); bmsg(monName(B.foe.species), "is hurt by poison.", 0); return; }
            B.menu = 0; B.cur = 0; B.phase = 1; return;
        }
        if (B.phase == 21) { battle_end(0); return; }
        if (B.phase == 22) { battle_end(1); return; }
    }
    if (B.phase != 1) return;
    if (B.menu == 0) {
        if (edge(P_R) && B.cur < 2) B.cur++;
        if (edge(P_L) && B.cur > 0) B.cur--;
        if (edge(P_D)) B.cur = (u8)((B.cur + 1) % 3);
        if (edge(P_U)) B.cur = (u8)((B.cur + 2) % 3);
        if (edge(P_A)) {
            if (B.cur == 2) { /* run */
                if (!B.kind && (rnd() & 1)) { bmsg("Got away safely.", 0, 0); B.phase = 21; B.fled = 1; }
                else bmsg("You cannot run from this fight.", 0, 0);
                return;
            }
            if (B.cur == 1) {
                u8 ball = 0; u8 b; const u8 *it;
                for (b = 1; b <= itemN(); b++) { it = itemR(b); if (g8(it, 8) == 0 && bag_count(b)) ball = b; }
                if (!ball) { bmsg("You have no balls left.", 0, 0); return; }
                battle_catch(ball); return;
            }
            B.menu = 1; B.cur = 0;
        }
        return;
    }
    /* move list */
    if (edge(P_R) && B.cur < 2) B.cur++;
    if (edge(P_L) && B.cur > 0) B.cur--;
    if (edge(P_D)) B.cur = (u8)((B.cur + 2) % 3);
    if (edge(P_U)) B.cur = (u8)((B.cur + 1) % 3);
    if (edge(P_B)) { B.menu = 0; return; }
    if (edge(P_A)) {
        u8 mv = B.own.moves[B.cur];
        if (!mv) return;
        B.menu = 0;
        battle_move(&B.own, &B.foe, mv, 1);
    }
}
/* ------------------------------------------------------------------ drawing helpers */
static u8 tscale = 1;
static void dtext(i16 x, i16 y, const char *s, u8 col) {
    u16 g; u8 r, c, ch;
    while (*s) {
        ch = (u8)*s++;
        if (ch >= 97 && ch <= 122) ch = (u8)(ch - 32);
        if (ch < 32 || ch > 95) ch = 32;
        g = FONT5[ch - 32];
        for (r = 0; r < 5; r++) for (c = 0; c < 3; c++) if (g & (1 << (r * 3 + c))) hal_rect((i16)(x + c * tscale), (i16)(y + r * tscale), tscale, tscale, col);
        x = (i16)(x + 4 * tscale);
    }
}
static u8 slen(const char *s) { u8 n = 0; while (s[n]) n++; return n; }
static void dtext_wrap(i16 x, i16 y, const char *s, u8 col, u8 maxc, u8 lines) {
    u8 l = 0;
    while (*s && l < lines) {
        char buf[42]; u8 n = 0, lastSpace = 0;
        while (*s && n < maxc) { if (*s == ' ' && n) lastSpace = n; buf[n++] = *s++; }
        if (*s && lastSpace) { s -= (u8)(n - lastSpace); n = lastSpace; }
        buf[n] = 0;
        dtext(x, (i16)(y + l * 7), buf, col);
        l++;
        while (*s == ' ') s++;
    }
}
static void box(i16 x, i16 y, i16 w, i16 h, u8 fill, u8 line) {
    hal_rect(x, y, w, h, fill);
    hal_rect(x, y, w, 1, line); hal_rect(x, (i16)(y + h - 1), w, 1, line);
    hal_rect(x, y, 1, h, line); hal_rect((i16)(x + w - 1), y, 1, h, line);
}
static void bar(i16 x, i16 y, i16 w, u8 v, u8 max, u8 col) {
    hal_rect(x, y, w, 3, 0);
    if (max) hal_rect(x, y, (i16)((u16)w * v / max), 3, col);
}
static u8 pal_of(u8 theme, u8 i) { return THEME_COL[theme > 23 ? 1 : theme][i & 3]; }

/* ------------------------------------------------------------------ story and dialog */
static u8 dialog_isStory;
static void dialog_begin(u8 kind, u8 arg) { dialogKind = kind; dialogArg = arg; dialogLine = 0; dialogN = 1; dialog_isStory = 0; mode = 3; }
static const char *dialog_text(void) {
    if (dialogKind == 9) return textAt(g8(storyR(dialogArg), 3));
    if (dialogKind == 1) return textAt(g8(gateR(dialogArg), 14));
    if (dialogKind == 2) return textAt(dialogArg);
    if (dialogKind == 3) { static const char *L[4] = {
        "The hedge is louder up close. It sounds like an old song.",
        "Everyone here knows your name. Even the dogs.",
        "They say the Hush started as a town that stopped answering.",
        "Eight crests is a lot of walking. Buy better shoes." }; return L[dialogArg & 3]; }
    if (dialogKind == 5) return "Use the arrow keys to walk. A talks, opens doors and starts battles. START opens your menu.";
    return "...";
}
static void story_advance(void) {
    u8 i;
    for (i = 0; i < storyQN; i++) { u16 bit = (u16)(1u << (g8(storyR(storyQueue[i]), 1) & 15)); if (!(S.storySeen & bit)) { S.storySeen |= bit; break; } }
    storyQN = 0; story_collect();
    if (storyQN) story_show(storyQueue[0]); else mode = 2;
}

/* ------------------------------------------------------------------ party helpers */
static void heal_party(void) { u8 i; for (i = 0; i < S.partyN; i++) { const u8 *r = monR(S.party[i].species); S.party[i].maxhp = statHp(g8(r, 13), S.party[i].level); S.party[i].hp = S.party[i].maxhp; } }
static void use_heal(u8 itemId) {
    const u8 *it = itemR(itemId);
    Mon *p = &S.party[S.active];
    u8 amt = g8(it, 12) ? g8(it, 12) : g8(it, 11);
    if (!bag_take(itemId)) return;
    if (g8(it, 9) == 3) { /* revive */ p->hp = (u8)(p->maxhp / 2 + 1); }
    else { p->hp = (u8)(p->hp + amt > p->maxhp ? p->maxhp : p->hp + amt); }
}

/* ------------------------------------------------------------------ maps and movement */
static u8 enter_map(u8 id, u8 x, u8 y, u8 gate_check) {
    u8 gid = 0, why = 0;
    if (gate_check && id >= 9 && id <= 8 + routeN()) why = gate_block(id, &gid);
    if (why) { dialog_begin(1, gid); return 0; }
    S.mapId = id; S.px = x; S.py = y; map_build(id); story_collect();
    if (storyQN) { story_show(storyQueue[0]); return 1; }
    return 1;
}
/* a hidden area hangs off the route that shares its gate record */
static u8 hidden_for_route(u8 routeId) {
    u8 i, g;
    if (routeId < 9 || routeId > 8 + routeN()) return 0;
    g = g8(routeR((u8)(routeId - 9)), 18);
    if (!g) return 0;
    for (i = 0; i < hideN(); i++) if (g8(hideR(i), 16) == g) return (u8)(9 + routeN() + i);
    return 0;
}
static u8 route_for_hidden(u8 hideIdx) {
    u8 i, g = g8(hideR(hideIdx), 16);
    for (i = 0; i < routeN(); i++) if (g8(routeR(i), 18) == g) return (u8)(9 + i);
    return 0;
}
static void move_player(i8 dx, i8 dy) {
    u8 nx = (u8)(S.px + dx), ny = (u8)(S.py + dy), k, id;
    if (nx >= MW || ny >= MH) {
        if (dx && S.px == 0 && EXITW) { enter_map(EXITW, (u8)(MW - 2), S.py, 1); return; }
        if (dx && S.px == MW - 1 && EXITE) { enter_map(EXITE, 1, S.py, 1); return; }
        return;
    }
    if (S.px == 0 && dx < 0 && EXITW) { enter_map(EXITW, (u8)(MW - 2), S.py, 1); return; }
    if (S.px == MW - 1 && dx > 0 && EXITE) { enter_map(EXITE, 1, S.py, 1); return; }
    if (npc_at(nx, ny, &k, &id)) return;
    if (tileAt(nx, ny) == T_CAVE) { u8 h = hidden_for_route(S.mapId); if (h) { enter_map(h, 1, (u8)(MH / 2), 1); return; } }
    if (solidAt(nx, ny)) return;
    S.px = nx; S.py = ny;
    if (tileAt(nx, ny) == T_GRASS && S.mapId >= 9) {
        const u8 *r = S.mapId <= 8 + routeN() ? routeR((u8)(S.mapId - 9)) : hideR((u8)(S.mapId - 9 - routeN()));
        u8 n = g8(r, S.mapId <= 8 + routeN() ? 19 : 17);
        if (n && (rnd() % 100) < 14) {
            u8 slot = (u8)(rnd() % n), ofs = S.mapId <= 8 + routeN() ? 20 : 18;
            u8 sp = g8(r, (u16)(ofs + slot * 2)), lv = g8(r, (u16)(ofs + slot * 2 + 1));
            if (sp > monN()) sp = 1;
            if (!lv) lv = 5;
            battle_begin(0, 0, sp, lv);
        }
    }
}
static void shop_begin(void) { B.menu = 0; B.cur = 0; mode = 6; }
static u8 shop_tier(void) { const u8 *t = townR(S.mapId); return g8(t, 20); }
static void shop_step(void) {
    u8 tier = shop_tier(), i, shown = 0, list[8], n = 0, price;
    for (i = 1; i <= itemN() && n < 8; i++) { const u8 *it = itemR(i); price = g16(it, 9); if (g8(it, 8) != 2 && price && price <= (u16)tier * 900) list[n++] = i; }
    if (!n) { mode = 2; return; }
    if (B.cur >= n) B.cur = 0;
    if (edge(P_D)) B.cur = (u8)((B.cur + 1) % n);
    if (edge(P_U)) B.cur = (u8)((B.cur + n - 1) % n);
    if (edge(P_B)) { mode = 2; return; }
    if (edge(P_A)) {
        u8 id = list[B.cur]; price = g16(itemR(id), 9);
        if (S.money >= price) { S.money = (u16)(S.money - price); bag_add(id, 1); hal_sound(0, 72, 8); }
        else hal_sound(0, 40, 6);
    }
    (void)shown;
}

static void interact(void) {
    u8 x, y, k, id, h;
    x = S.px; y = (u8)(S.py - 1); if (npc_at(x, y, &k, &id)) goto found;
    y = (u8)(S.py + 1); if (npc_at(x, y, &k, &id)) goto found;
    x = (u8)(S.px - 1); y = S.py; if (npc_at(x, y, &k, &id)) goto found;
    x = (u8)(S.px + 1); y = S.py; if (npc_at(x, y, &k, &id)) goto found;
    /* doors in front of you */
    { u8 tx = S.px, ty = S.py, t = 0; u8 d;
      for (d = 0; d < 4; d++) { u8 nx = (u8)(tx + (d == 2 ? -1 : d == 3 ? 1 : 0)), ny = (u8)(ty + (d == 0 ? -1 : d == 1 ? 1 : 0)); if (tileAt(nx, ny) == T_DOOR) { t = 1; tx = nx; ty = ny; } }
      if (t) {
          if (tx == 5) shop_begin();
          else if (tx == 9) { heal_party(); dialog_begin(2, 0); dialogKind = 3; dialogArg = 2; }
          else if (tx == 13) { dialog_begin(3, 0); }
          else { dialog_begin(3, 3); }
          return;
      }
      if (tileAt(S.px, S.py) == T_CAVE) { h = hidden_for_route(S.mapId); if (h) { enter_map(h, 1, (u8)(MH / 2), 1); return; } }
    }
    if (tileAt(S.px, S.py) == T_CAVE) { h = hidden_for_route(S.mapId); if (h) enter_map(h, 1, (u8)(MH / 2), 1); }
    return;
found:
    if (k == K_LEADER && S.crests < 8) { battle_begin(1, id, 0, 0); return; }
    if (k == K_LEADER) { dialog_begin(3, 1); return; }
    if (k == K_SHOP) { shop_begin(); return; }
    if (k == K_HEAL) { heal_party(); dialog_begin(3, 2); return; }
    if (k == K_TRAINER) { battle_begin(1, id, 0, 0); return; }
    if (k == K_GUARDIAN) { battle_begin(0, 0, id ? id : 1, 46); return; }
    dialog_begin(3, id);
}

/* win a crest after a leader battle: the story flag opens the next gate */
static void after_crest(u8 trainerId) {
    u8 i, town = 0;
    for (i = 1; i <= townN(); i++) if (g8(townR(i), 19) == trainerId) town = i;
    if (!town) return;
    if (S.crests < town) S.crests = town;
    S.flags |= (u16)(1u << (town & 15));
    /* the key items the story hands out, in order */
    if (town == 2) bag_add(14, 1);
    if (town == 3) bag_add(13, 1);
    if (town == 4) bag_add(17, 1);
    if (town == 5) bag_add(18, 1);
    if (town == 6) bag_add(15, 1);
    if (town == 8) bag_add(16, 1);
    dialog_begin(3, town);
    story_collect();
}

/* ------------------------------------------------------------------ menu */
static u8 menuSel, menuTab;
static void menu_step(void) {
    const char *items[7] = { "PARTY", "DEX", "BAG", "CRESTS", "SAVE", "HELP", "CLOSE" };
    if (edge(P_B) || edge(P_START)) { mode = 2; return; }
    if (edge(P_D)) menuSel = (u8)((menuSel + 1) % 7);
    if (edge(P_U)) menuSel = (u8)((menuSel + 6) % 7);
    if (edge(P_A)) {
        if (menuSel == 0) menuTab = 1;
        else if (menuSel == 1) menuTab = 2;
        else if (menuSel == 2) menuTab = 3;
        else if (menuSel == 3) menuTab = 4;
        else if (menuSel == 4) { game_save(); dialog_begin(5, 0); }
        else if (menuSel == 5) dialog_begin(5, 0);
        else mode = 2;
    }
    (void)items;
}

/* ------------------------------------------------------------------ field drawing */
static void draw_tile(u8 t, i16 x, i16 y, u8 theme) {
    u8 floorC = pal_of(theme, 0), wallC = pal_of(theme, 1), accC = pal_of(theme, 2), grassC = pal_of(theme, 3);
    switch (t) {
    case T_WALL: hal_rect(x, y, 8, 8, wallC); hal_rect(x, y, 8, 1, accC); hal_rect(x, (i16)(y + 3), 8, 1, 0); break;
    case T_BUILD: hal_rect(x, y, 8, 8, wallC); hal_rect((i16)(x + 2), (i16)(y + 2), 4, 4, accC); break;
    case T_WATER: hal_rect(x, y, 8, 8, 4); hal_rect((i16)(x + 1), (i16)(y + 2), 4, 1, 5); hal_rect((i16)(x + 4), (i16)(y + 5), 3, 1, 5); break;
    case T_GRASS: hal_rect(x, y, 8, 8, floorC); hal_rect((i16)(x + 1), (i16)(y + 2), 1, 3, grassC); hal_rect((i16)(x + 4), (i16)(y + 1), 1, 3, grassC); hal_rect((i16)(x + 6), (i16)(y + 4), 1, 3, grassC); break;
    case T_DOOR: hal_rect(x, y, 8, 8, 0); hal_rect((i16)(x + 1), (i16)(y + 1), 6, 7, accC); break;
    case T_CAVE: hal_rect(x, y, 8, 8, 0); hal_rect((i16)(x + 1), (i16)(y + 3), 6, 5, 1); break;
    case T_PATH: hal_rect(x, y, 8, 8, 6); break;
    default: hal_rect(x, y, 8, 8, floorC); if ((x + y) & 8) hal_rect((i16)(x + 2), (i16)(y + 5), 2, 1, accC); break;
    }
}
static void draw_person(i16 x, i16 y, u8 shirt, u8 skin) {
    hal_rect((i16)(x + 2), (i16)(y + 1), 4, 4, skin);
    hal_rect((i16)(x + 1), (i16)(y + 5), 6, 4, shirt);
    hal_rect((i16)(x + 2), (i16)(y + 9), 1, 2, 0); hal_rect((i16)(x + 5), (i16)(y + 9), 1, 2, 0);
}

static void draw_field(void) {
    u8 theme = map_theme(S.mapId), cx, cy, tx, ty;
    i16 sx, sy, vw = (i16)(HAL_SCR_W / 8), vh = (i16)((HAL_SCR_H - 18) / 8);
    cx = (u8)(S.px > vw / 2 ? (S.px - vw / 2 > MW - vw ? (MW > vw ? MW - vw : 0) : S.px - vw / 2) : 0);
    cy = (u8)(S.py > vh / 2 ? (S.py - vh / 2 > MH - vh ? (MH > vh ? MH - vh : 0) : S.py - vh / 2) : 0);
    hal_clear(pal_of(theme, 0));
    for (ty = 0; ty < vh; ty++) for (tx = 0; tx < vw; tx++) {
        u8 mx = (u8)(cx + tx), my = (u8)(cy + ty);
        sx = (i16)(tx * 8); sy = (i16)(ty * 8);
        if (mx < MW && my < MH) draw_tile(tileAt(mx, my), sx, sy, theme);
    }
    for (tx = 0; tx < NNPC; tx++) {
        if (NPC[tx].x < cx || NPC[tx].y < cy || NPC[tx].x >= cx + vw || NPC[tx].y >= cy + vh) continue;
        sx = (i16)((NPC[tx].x - cx) * 8); sy = (i16)((NPC[tx].y - cy) * 8 - 2);
        draw_person(sx, sy, (u8)(2 + (NPC[tx].kind % 4)), 6);
    }
    sx = (i16)((S.px - cx) * 8); sy = (i16)((S.py - cy) * 8 - 2);
    draw_person(sx, sy, 5, 6);
    hal_rect(sx, (i16)(sy - 2), 8, 1, 0);
    /* HUD */
    hal_rect(0, (i16)(HAL_SCR_H - 18), HAL_SCR_W, 18, 0);
    dtext(2, (i16)(HAL_SCR_H - 15), map_name(S.mapId), 7);
    hal_rect(2, (i16)(HAL_SCR_H - 8), 6, 6, 7);
    dtext(10, (i16)(HAL_SCR_H - 8), "CREST", 7);
    { char b[4]; b[0] = (char)('0' + (S.crests % 10)); b[1] = 0; dtext(32, (i16)(HAL_SCR_H - 8), b, 7); }
    { char b[8]; u16 m = S.money; u8 i = 0, j; char t[6]; if (!m) t[i++] = '0'; while (m) { t[i++] = (char)('0' + m % 10); m /= 10; } for (j = 0; j < i; j++) b[j] = t[i - 1 - j]; b[i] = 0; dtext((i16)(HAL_SCR_W - 4 * (i + 1) - 2), (i16)(HAL_SCR_H - 8), b, 7); }
}

/* ------------------------------------------------------------------ battle drawing */
static void draw_battle(void) {
    const u8 *fr = monR(B.foe.species), *or = monR(B.own.species);
    u8 ty = map_theme(S.mapId);
#ifdef HAL_3D_BATTLE
    /* the DS / N64 / PlayStation battle stands in a small 3D arena: a perspective floor, a horizon with
       hills, and the two monsters at different depths so the fight has a room around it. */
    i16 hor = (i16)(HAL_SCR_H / 3), y, x, half = (i16)(HAL_SCR_W / 2);
    hal_clear(pal_of(ty, 1));
    hal_rect(0, 0, HAL_SCR_W, (i16)(hor - 12), 4);
    hal_rect(0, (i16)(hor - 12), HAL_SCR_W, 6, 5);
    for (x = 0; x < HAL_SCR_W; x += 16) {
        i16 hh = (i16)(6 + (x * 7 % 13));
        hal_rect(x, (i16)(hor - 12 - hh), 24, hh, pal_of(ty, 2));
    }
    hal_rect(0, hor, HAL_SCR_W, (i16)(HAL_SCR_H - hor), pal_of(ty, 0));
    for (y = hor; y < HAL_SCR_H; y += 6) {
        i16 t = (i16)((y - hor) * (y - hor) / 9 + 4);
        hal_rect(0, y, HAL_SCR_W, 1, (u8)(t & 1 ? pal_of(ty, 3) : pal_of(ty, 1)));
    }
    for (x = -HAL_SCR_W; x < HAL_SCR_W * 2; x += 24) {
        i16 bx = (i16)(half + (i16)(((i32)(x - half) * 3) / 2));
        for (y = hor; y < HAL_SCR_H; y += 3) hal_rect((i16)(half + (i16)(((i32)(bx - half) * (y - hor)) / (HAL_SCR_H - hor))), y, 1, 2, pal_of(ty, 3));
    }
    /* nearer monster lower and larger, farther one higher and smaller, both bobbing a little */
    hal_creature((i16)(HAL_SCR_W - 96), (i16)(hor - 46 + (i16)((S.money + B.foe.hp) & 3)), 64, g8(fr, 20), g8(fr, 21), 1);
    hal_creature((i16)(24), (i16)(hor + 4), 78, g8(or, 20), g8(or, 21), 0);
#else
    hal_clear(pal_of(ty, 0));
    hal_rect(0, 0, HAL_SCR_W, 22, pal_of(ty, 1));
    hal_rect(0, 22, HAL_SCR_W, 44, pal_of(ty, 3));
    hal_rect(0, 66, HAL_SCR_W, (i16)(HAL_SCR_H - 66), pal_of(ty, 0));
    hal_creature((i16)(HAL_SCR_W - 64), 12, 48, g8(fr, 20), g8(fr, 21), 1);
    hal_creature(16, 34, 44, g8(or, 20), g8(or, 21), 0);
#endif
    box(2, 2, (i16)(HAL_SCR_W / 2), 15, 0, 7);
    dtext(4, 4, monName(B.foe.species), 7);
    { char b[6]; b[0] = 'L'; b[1] = (char)('0' + (B.foe.level / 10) % 10); b[2] = (char)('0' + B.foe.level % 10); b[3] = 0; if (b[1] == '0') { b[1] = b[2]; b[2] = 0; } dtext(4, 10, b, 7); }
    bar(4, 15, (i16)(HAL_SCR_W / 2 - 6), B.foe.hp, B.foe.maxhp, 3);
    box(2, 62, (i16)(HAL_SCR_W / 2), 15, 0, 7);
    dtext(4, 64, monName(B.own.species), 7);
    bar(4, 73, (i16)(HAL_SCR_W / 2 - 6), B.own.hp, B.own.maxhp, 2);
    { char b[10]; b[0] = (char)('0' + B.own.hp / 100 % 10); b[1] = (char)('0' + B.own.hp / 10 % 10); b[2] = (char)('0' + B.own.hp % 10); b[3] = '/'; b[4] = (char)('0' + B.own.maxhp / 100 % 10); b[5] = (char)('0' + B.own.maxhp / 10 % 10); b[6] = (char)('0' + B.own.maxhp % 10); b[7] = 0; dtext(4, 70, b, 7); }
    /* message / menus */
    box(0, (i16)(HAL_SCR_H - 44), HAL_SCR_W, 44, 0, 7);
    if (B.phase == 1) {
        if (B.menu == 0) {
            const char *opts[3] = { "FIGHT", "BALL", "RUN" }; u8 i;
            for (i = 0; i < 3; i++) { dtext((i16)(6 + i * 50), (i16)(HAL_SCR_H - 34), opts[i], B.cur == i ? 2 : 7); if (B.cur == i) hal_rect((i16)(4 + i * 50), (i16)(HAL_SCR_H - 36), 44, 1, 2); }
            dtext(6, (i16)(HAL_SCR_H - 12), monName(B.own.species), 7);
            dtext(6, (i16)(HAL_SCR_H - 22), mTypeName(g8(or, 11)), 5);
            dtext(80, (i16)(HAL_SCR_H - 22), "HP", 5);
        } else {
            u8 i;
            for (i = 0; i < 3; i++) {
                u8 mv = B.own.moves[i];
                if (!mv) continue;
                dtext(6, (i16)(HAL_SCR_H - 38 + i * 8), moveName(mv), B.cur == i ? 2 : 7);
                dtext((i16)(HAL_SCR_W - 40), (i16)(HAL_SCR_H - 38 + i * 8), mTypeName(g8(movR(mv), 8)), 5);
            }
        }
    } else {
        dtext_wrap(4, (i16)(HAL_SCR_H - 38), (const char *)B.msg, 7, 39, 3);
        dtext((i16)(HAL_SCR_W - 8), (i16)(HAL_SCR_H - 8), "A", 5);
    }
}

/* ------------------------------------------------------------------ other screens */
static void draw_dialog(void) {
    draw_field();
    box(0, (i16)(HAL_SCR_H - 46), HAL_SCR_W, 46, 0, 7);
    dtext_wrap(4, (i16)(HAL_SCR_H - 40), dialog_text(), 7, 39, 4);
    dtext((i16)(HAL_SCR_W - 8), (i16)(HAL_SCR_H - 8), "A", 5);
}
static void draw_story(void) {
    hal_clear(0);
    hal_rect(0, 0, HAL_SCR_W, 14, 1);
    dtext(4, 4, "HOLLOW CHORUS", 7);
    dtext_wrap(4, 22, textAt(g8(storyR(dialogArg), 3)), 7, 39, 8);
    dtext((i16)(HAL_SCR_W - 8), (i16)(HAL_SCR_H - 8), "A", 5);
}
static void draw_menu(void) {
    const char *items[7] = { "PARTY", "DEX", "BAG", "CRESTS", "SAVE", "HELP", "CLOSE" }; u8 i;
    draw_field();
    box(4, 10, (i16)(HAL_SCR_W - 8), (i16)(HAL_SCR_H - 40), 0, 7);
    dtext(8, 14, "MENU", 2);
    if (menuTab == 0) {
        for (i = 0; i < 7; i++) dtext(10, (i16)(26 + i * 8), items[i], menuSel == i ? 2 : 7);
    } else if (menuTab == 1) {
        for (i = 0; i < S.partyN; i++) {
            dtext(8, (i16)(26 + i * 12), monName(S.party[i].species), 7);
            bar(80, (i16)(28 + i * 12), 50, S.party[i].hp, S.party[i].maxhp, 3);
        }
        if (!S.partyN) dtext(8, 26, "EMPTY", 5);
    } else if (menuTab == 2) {
        dtext(8, 26, "SEEN", 5); { char b[4]; b[0] = (char)('0' + dex_count(S.seen) / 100 % 10); b[1] = (char)('0' + dex_count(S.seen) / 10 % 10); b[2] = (char)('0' + dex_count(S.seen) % 10); b[3] = 0; dtext(40, 26, b, 7); }
        dtext(8, 36, "CAUGHT", 5); { char b[4]; b[0] = (char)('0' + dex_count(S.caught) / 100 % 10); b[1] = (char)('0' + dex_count(S.caught) / 10 % 10); b[2] = (char)('0' + dex_count(S.caught) % 10); b[3] = 0; dtext(48, 36, b, 7); }
        dtext(8, 46, "GOAL", 5); { char b[4]; b[0] = (char)('0' + g16(META_P, 34) / 100 % 10); b[1] = (char)('0' + g16(META_P, 34) / 10 % 10); b[2] = (char)('0' + g16(META_P, 34) % 10); b[3] = 0; dtext(40, 46, b, 7); }
    } else if (menuTab == 3) {
        u8 shown = 0;
        for (i = 1; i <= itemN() && shown < 6; i++) if (S.bag[i]) { dtext(8, (i16)(26 + shown * 9), itemName(i), 7); { char b[3]; b[0] = 'X'; b[1] = (char)('0' + S.bag[i] % 10); b[2] = 0; dtext(120, (i16)(26 + shown * 9), b, 5); } shown++; }
        if (!shown) dtext(8, 26, "NOTHING YET", 5);
    } else if (menuTab == 4) {
        for (i = 1; i <= townN(); i++) {
            u8 got = S.crests >= i;
            dtext(8, (i16)(24 + (i - 1) * 8), townName(i), got ? 7 : 5);
            dtext((i16)(HAL_SCR_W - 26), (i16)(24 + (i - 1) * 8), got ? "YES" : "---", got ? 3 : 5);
        }
    }
    dtext(6, (i16)(HAL_SCR_H - 30), "B BACK", 5);
}
static void draw_shop(void) {
    u8 tier = shop_tier(), i, n = 0, list[8]; u16 price;
    for (i = 1; i <= itemN() && n < 8; i++) { const u8 *it = itemR(i); price = g16(it, 9); if (g8(it, 8) != 2 && price && price <= (u16)tier * 900) list[n++] = i; }
    hal_clear(0);
    hal_rect(0, 0, HAL_SCR_W, 12, 4);
    dtext(4, 3, "SHOP", 7);
    dtext((i16)(HAL_SCR_W - 40), 3, "$$", 7);
    for (i = 0; i < n; i++) {
        const u8 *it = itemR(list[i]);
        dtext(4, (i16)(18 + i * 9), itemName(list[i]), B.cur == i ? 2 : 7);
        { char b[6]; u16 pr = g16(it, 9); u8 k = 0; b[k++] = (char)('0' + pr / 1000 % 10); b[k++] = (char)('0' + pr / 100 % 10); b[k++] = (char)('0' + pr / 10 % 10); b[k++] = (char)('0' + pr % 10); b[k] = 0; dtext((i16)(HAL_SCR_W - 30), (i16)(18 + i * 9), b, 6); }
        if (S.bag[list[i]]) { char b[3]; b[0] = 'X'; b[1] = (char)('0' + S.bag[list[i]] % 10); b[2] = 0; dtext((i16)(HAL_SCR_W - 46), (i16)(18 + i * 9), b, 5); }
    }
    box(0, (i16)(HAL_SCR_H - 22), HAL_SCR_W, 22, 0, 7);
    dtext(4, (i16)(HAL_SCR_H - 18), "A BUY  B LEAVE", 5);
    { char b[8]; u16 m = S.money; u8 k = 0, j; char t[6]; while (m) { t[k++] = (char)('0' + m % 10); m /= 10; } if (!k) t[k++] = '0'; for (j = 0; j < k; j++) b[j] = t[k - 1 - j]; b[k] = 0; dtext((i16)(HAL_SCR_W - 4 * (k + 1) - 4), (i16)(HAL_SCR_H - 18), b, 7); }
}
static void draw_title(void) {
    u8 i;
    hal_clear(1);
    for (i = 0; i < 6; i++) hal_rect(0, (i16)(i * 8), HAL_SCR_W, 8, (u8)(1 + (i & 1)));
    box(4, 26, (i16)(HAL_SCR_W - 8), 34, 0, 9);
    dtext(10, 32, "HOLLOW", 7);
    dtext(10, 42, "CHORUS", 7);
    dtext(10, 52, "151 MONSTERS", 5);
    hal_creature((i16)(HAL_SCR_W / 2 - 20), 68, 40, 6, 12, 0);
    dtext(12, (i16)(HAL_SCR_H - 40), "A START", 7);
    dtext(12, (i16)(HAL_SCR_H - 30), "START MENU", 5);
    dtext(12, (i16)(HAL_SCR_H - 18), "NOTAREAL 2026", 5);
}

/* ------------------------------------------------------------------ boot and loop */
static u8 starterSel;
static void game_new(void) {
    u8 i, t = g8(META_P, 32);
    for (i = 0; i < (u8)sizeof(S); i++) ((u8 *)&S)[i] = 0;
    S.mapId = t; S.px = 10; S.py = 8; S.money = g16(META_P, 36); S.active = 0; S.crests = 0;
    S.partyN = 0;
    party_give((u8)(1 + starterSel * 3), 5);
    bag_add(1, 5); bag_add(5, 2);
    S.flags |= 1;
    map_build(t);
    mode = 2;
    story_collect();
    if (storyQN) story_show(storyQueue[0]);
}
/* A bare engine ROM has no game data patched in yet: every section pointer is NULL and game_boot used to read through them (N64: NULL pointer
   dereference at boot). Show a plain notice and idle instead; the kit patches a game in and the normal boot path runs. */
static void no_game(void) {
    for (;;) { hal_clear(0); tscale = 2; dtext(20, 100, "NO GAME DATA", 7); tscale = 1; dtext(20, 124, "PATCH A GAME WITH THE KIT", 7); hal_frame(); }
}
static void game_boot(void) {
    data_init();
    if (!META_P) no_game();
    mode = 0; starterSel = 0; menuSel = 0; menuTab = 0;
    S.mapId = g8(META_P, 32); S.px = 10; S.py = 8; S.money = g16(META_P, 36); S.partyN = 0; S.active = 0; S.crests = 0; S.flags = 0;
    map_build(S.mapId);
}
static void game_step(void) {
    u8 i;
    lastPressed = (u8)(pad & ~prev);
    switch (mode) {
    case 0:
        if (edge(P_L) || edge(P_R)) starterSel = (u8)((starterSel + 1) % 3);
        if (edge(P_A)) {
            if (game_load()) { map_build(S.mapId); mode = 2; }
            else { mode = 1; }
        }
        break;
    case 1:
        if (edge(P_L)) starterSel = (u8)((starterSel + 2) % 3);
        if (edge(P_R)) starterSel = (u8)((starterSel + 1) % 3);
        if (edge(P_A)) game_new();
        break;
    case 2:
        if (edge(P_START)) { mode = 5; menuTab = 0; }
        else if (edge(P_A)) interact();
        else if (edge(P_U)) move_player(0, -1);
        else if (edge(P_D)) move_player(0, 1);
        else if (edge(P_L)) move_player(-1, 0);
        else if (edge(P_R)) move_player(1, 0);
        break;
    case 3:
        if (edge(P_A)) mode = 2;
        break;
    case 8:
        if (edge(P_A)) story_advance();
        break;
    case 4:
        battle_step(pad);
        break;
    case 5: menu_step(); break;
    case 6: shop_step(); break;
    default: break;
    }
    (void)i;
}
static void game_draw(void) {
    switch (mode) {
    case 0: draw_title(); break;
    case 1: hal_clear(0); dtext(6, 20, "CHOOSE YOUR FIRST MONSTER", 7); hal_creature(20, 40, 40, g8(monR((u8)(1 + starterSel * 3)), 20), g8(monR((u8)(1 + starterSel * 3)), 21), 0); dtext(6, 100, monName((u8)(1 + starterSel * 3)), 7); dtext(6, 110, mTypeName(g8(monR((u8)(1 + starterSel * 3)), 11)), 5); dtext(6, (i16)(HAL_SCR_H - 12), "L/R CHOOSE  A START", 5); break;
    case 3: draw_dialog(); break;
    case 4: draw_battle(); break;
    case 5: draw_menu(); break;
    case 6: draw_shop(); break;
    case 8: draw_story(); break;
    default: draw_field(); break;
    }
}
#ifdef HAL_BOTTOM
/* The DS bottom screen: the party you are carrying, its HP, money, crests and dex count, redrawn a few times a
 * second so the top screen keeps the game and the panel keeps the numbers. */
static void btext(i16 x, i16 y, const char *s, u8 col) {
    u16 g; u8 r, c, ch;
    while (*s) {
        ch = (u8)*s++;
        if (ch >= 97 && ch <= 122) ch = (u8)(ch - 32);
        if (ch < 32 || ch > 95) ch = 32;
        g = FONT5[ch - 32];
        for (r = 0; r < 5; r++) for (c = 0; c < 3; c++) if (g & (1 << (r * 3 + c))) hal_bottom_rect((i16)(x + c), (i16)(y + r), 1, 1, col);
        x = (i16)(x + 4);
    }
}
static void dpanel(void) {
    u8 i, k; i16 y; u16 m; char b[12];
    u8 dex = 0;
    hal_bottom_clear(1);
    hal_bottom_rect(0, 0, 256, 13, 3);
    btext(4, 4, "PARTY", 0);
    btext(150, 4, S.mapId >= 1 && S.mapId <= townN() ? townName(S.mapId) : "ON THE ROAD", 0);
    for (i = 0; i < S.partyN && i < 6; i++) {
        y = (i16)(18 + i * 15);
        btext(4, y, monName(S.party[i].species), 0);
        b[0] = 'L'; k = 1; if (S.party[i].level >= 10) b[k++] = (char)('0' + S.party[i].level / 10); b[k++] = (char)('0' + S.party[i].level % 10); b[k] = 0;
        btext(66, y, b, 0);
        hal_bottom_rect(90, (i16)(y + 1), 150, 5, 8);
        if (S.party[i].maxhp) hal_bottom_rect(90, (i16)(y + 1), (i16)(150 * S.party[i].hp / S.party[i].maxhp), 5, (u8)(S.party[i].hp ? 2 : 6));
    }
    hal_bottom_rect(0, 170, 256, 22, 3);
    btext(4, 175, "MONEY", 0);
    m = S.money; k = 0; do { b[k++] = (char)('0' + m % 10); m /= 10; } while (m && k < 10);
    { char d2[12]; u8 j; for (j = 0; j < k; j++) d2[j] = b[k - 1 - j]; d2[k] = 0; btext(40, 175, d2, 0); }
    btext(120, 175, "CRESTS", 0); b[0] = (char)('0' + S.crests); b[1] = 0; btext(164, 175, b, 0);
    for (i = 0; i < DEX_BYTES * 8; i++) if (S.caught[i >> 3] & (1 << (i & 7))) dex++;
    btext(184, 175, "DEX", 0); b[0] = (char)('0' + dex / 100); b[1] = (char)('0' + (dex / 10) % 10); b[2] = (char)('0' + dex % 10); b[3] = 0; btext(208, 175, b, 0);
    btext(4, 184, "TOUCH OR A: MENU    START: SAVE", 0);
}
#endif

void main(void) {
    u16 frames = 0;
    hal_init();
    game_boot();
    for (;;) {
        pad = hal_pad();
        game_step();
        game_draw();
#ifdef HAL_BOTTOM
        if (!(frames++ & 15)) dpanel();
#endif
        hal_frame();
        prev = pad;
    }
}

