/* mh_core.h - Moonlight Holler DS game rules in plain C (no libnds): items, inventory/chest containers with drag-drop and trash, the clock, crop plots,
 * the touch keyboard's text buffer, pins on the map and the save record.  main.c draws and reads input; tests/test_moonlight_core.c checks all of this with the host compiler.
 * Everything a game maker would change is a table at the top (items, crops, clock speed, prices) so the studio can expose it. */
#pragma once
#include <stdint.h>
#include <string.h>

/* ---------------------------------------------------------------- items */
enum { IT_NONE, IT_HOE, IT_CAN, IT_TURNIP_SEED, IT_PUMPKIN_SEED, IT_CARROT_SEED, IT_TURNIP, IT_PUMPKIN, IT_CARROT, IT_EGG, IT_HAY, IT_FLOWER, IT_ROD, IT_FISH, IT_WOOD, IT_STONE, IT_ORE, IT_GRILLED, IT_STEW, IT_PIE, IT_NITEMS };
#define MH_DATA_ITEMS 12   /* items 1..11 live in the studio data block; later ones keep built-in defaults */
enum { K_NONE, K_TOOL, K_SEED, K_CROP, K_GOODS };
typedef struct { char name[13]; uint8_t kind, stack; uint16_t sell; uint8_t crop; char code[3]; uint16_t col; uint16_t buy; } MhItem;   /* crop: which crop a seed grows / a crop item is */
#define RGB5(r, g, b) ((uint16_t)((r) | ((g) << 5) | ((b) << 10) | 0x8000))
static MhItem MH_ITEMS[IT_NITEMS] = {
    { "", K_NONE, 0, 0, 0, "", 0, 0 },
    { "HOE", K_TOOL, 1, 0, 0, "HO", RGB5(20, 14, 6), 0 },
    { "WATER CAN", K_TOOL, 1, 0, 0, "WC", RGB5(6, 14, 28), 0 },
    { "TURNIP SEED", K_SEED, 99, 10, 1, "TS", RGB5(26, 26, 26), 20 },
    { "PUMPKIN SEED", K_SEED, 99, 25, 2, "PS", RGB5(28, 20, 4), 50 },
    { "CARROT SEED", K_SEED, 99, 15, 3, "CS", RGB5(28, 14, 4), 30 },
    { "TURNIP", K_CROP, 99, 35, 1, "TU", RGB5(28, 24, 28), 0 },
    { "PUMPKIN", K_CROP, 99, 90, 2, "PU", RGB5(31, 17, 2), 0 },
    { "CARROT", K_CROP, 99, 50, 3, "CA", RGB5(31, 12, 2), 0 },
    { "EGG", K_GOODS, 99, 20, 0, "EG", RGB5(30, 29, 24), 0 },
    { "HAY", K_GOODS, 99, 5, 0, "HY", RGB5(26, 24, 8), 8 },
    { "WILDFLOWER", K_GOODS, 99, 12, 0, "FL", RGB5(28, 10, 24), 0 },
    { "FISHING ROD", K_TOOL, 1, 0, 0, "FR", RGB5(18, 12, 4), 0 },
    { "FISH", K_GOODS, 99, 40, 0, "FI", RGB5(10, 20, 28), 0 },
    { "WOOD", K_GOODS, 99, 8, 0, "WD", RGB5(16, 10, 4), 12 },
    { "STONE", K_GOODS, 99, 10, 0, "ST", RGB5(18, 18, 18), 15 },
    { "IRON ORE", K_GOODS, 99, 45, 0, "OR", RGB5(22, 12, 8), 0 },
    { "GRILLED FISH", K_GOODS, 99, 110, 0, "GF", RGB5(28, 18, 8), 0 },
    { "VEG STEW", K_GOODS, 99, 120, 0, "SW", RGB5(26, 14, 6), 0 },
    { "PUMPKIN PIE", K_GOODS, 99, 260, 0, "PI", RGB5(30, 20, 6), 0 },
};
/* cooking: two ingredients make one dish; the kitchen cooks the first recipe the bag can pay for */
static const uint8_t MH_RECIPES[3][3] = { { IT_FISH, IT_WOOD, IT_GRILLED }, { IT_TURNIP, IT_CARROT, IT_STEW }, { IT_PUMPKIN, IT_EGG, IT_PIE } };
/* crops: days to grow when watered each day, the item it gives, and how many */
typedef struct { char name[10]; uint8_t days, yield_item, yield_n; uint16_t col; } MhCrop;
static MhCrop MH_CROPS[4] = { { "", 0, 0, 0, 0 }, { "TURNIP", 4, IT_TURNIP, 1, RGB5(24, 20, 26) }, { "PUMPKIN", 8, IT_PUMPKIN, 1, RGB5(30, 16, 2) }, { "CARROT", 5, IT_CARROT, 2, RGB5(30, 12, 2) } };

/* ---------------------------------------------------------------- containers: bag and chests share this */
#define MH_SLOTS 24
typedef struct { uint8_t id, n; } MhSlot;
typedef struct { MhSlot s[MH_SLOTS]; } MhBox;
static inline int box_add(MhBox *b, int id, int n) {           /* returns how many did NOT fit */
    if (id <= 0 || id >= IT_NITEMS) return n; int mx = MH_ITEMS[id].stack;
    for (int i = 0; i < MH_SLOTS && n > 0; i++) if (b->s[i].id == id && b->s[i].n < mx) { int t = mx - b->s[i].n; if (t > n) t = n; b->s[i].n += t; n -= t; }
    for (int i = 0; i < MH_SLOTS && n > 0; i++) if (!b->s[i].id) { int t = n > mx ? mx : n; b->s[i].id = id; b->s[i].n = t; n -= t; }
    return n; }
static inline int box_remove(MhBox *b, int id, int n) { for (int i = 0; i < MH_SLOTS && n > 0; i++) if (b->s[i].id == id) { int t = b->s[i].n < n ? b->s[i].n : n; b->s[i].n -= t; n -= t; if (b->s[i].n <= 0) b->s[i].id = b->s[i].n = 0; } return n == 0; }
static inline int box_count(const MhBox *b, int id) { int c = 0; for (int i = 0; i < MH_SLOTS; i++) if (b->s[i].id == id) c += b->s[i].n; return c; }
static inline int box_take1(MhBox *b, int slot) { if (slot < 0 || slot >= MH_SLOTS || !b->s[slot].id) return 0; int id = b->s[slot].id; if (--b->s[slot].n <= 0) b->s[slot].id = b->s[slot].n = 0; return id; }
/* drag one slot onto another (possibly in another box): same item merges up to the stack limit, otherwise the two swap; dropping on the source is a no-op */
static inline int box_drop(MhBox *src, int i, MhBox *dst, int j) {
    if (i < 0 || j < 0 || i >= MH_SLOTS || j >= MH_SLOTS || !src->s[i].id) return 0; if (src == dst && i == j) return 0;
    MhSlot *a = &src->s[i], *c = &dst->s[j];
    if (c->id == a->id) { int mx = MH_ITEMS[a->id].stack, t = mx - c->n; if (t > a->n) t = a->n; c->n += t; a->n -= t; if (a->n <= 0) a->id = a->n = 0; return 1; }
    MhSlot t = *a; *a = *c; *c = t; return 1; }
static inline int box_trash(MhBox *b, int i) { if (i < 0 || i >= MH_SLOTS || !b->s[i].id) return 0; b->s[i].id = b->s[i].n = 0; return 1; }
static inline int box_sell(MhBox *b, int i, int *gold) { if (i < 0 || i >= MH_SLOTS || !b->s[i].id) return 0; *gold += MH_ITEMS[b->s[i].id].sell * b->s[i].n; b->s[i].id = b->s[i].n = 0; return 1; }

/* ---------------------------------------------------------------- clock: 6:00 to 26:00 (2 am); passing out costs the day's tidy-up */
#define MH_DAY_START 360
#define MH_DAY_END (26 * 60)
static int mh_minf = 42;           /* video frames per game minute (60 fps: 42 makes a day about 14 real minutes); the MHDT block can change it */
#define MH_MIN_FRAMES mh_minf
typedef struct { int day, min, sub; } MhClock;
static inline void clock_init(MhClock *c) { c->day = 1; c->min = MH_DAY_START; c->sub = 0; }
static inline int clock_tick(MhClock *c) { if (++c->sub >= MH_MIN_FRAMES) { c->sub = 0; if (c->min < MH_DAY_END) c->min++; } return c->min >= MH_DAY_END; }   /* 1 = past bedtime */
static inline void clock_str(const MhClock *c, char *o) { int h = (c->min / 60) % 24, m = c->min % 60, ap = h >= 12; int h12 = h % 12 ? h % 12 : 12; o[0] = h12 >= 10 ? '1' : ' '; o[1] = '0' + h12 % 10; o[2] = ':'; o[3] = '0' + m / 10; o[4] = '0' + m % 10; o[5] = ap ? 'P' : 'A'; o[6] = 'M'; o[7] = 0; }
/* daylight 0..32: dark at night, ramps through dawn (5-8) and dusk (17-20) */
static inline int daylight(int min) { int h10 = min * 10 / 60; if (h10 >= 80 && h10 <= 170) return 32; if (h10 < 50 || h10 > 200) return 6; if (h10 < 80) return 6 + (h10 - 50) * 26 / 30; return 32 - (h10 - 170) * 26 / 30; }

/* ---------------------------------------------------------------- the farm plots */
#define MH_PW 8
#define MH_PH 6
enum { P_GRASS, P_TILLED, P_PLANTED };
typedef struct { uint8_t state, crop, age, watered; } MhPlot;
typedef struct { MhPlot p[MH_PW * MH_PH]; } MhFarm;
static inline int farm_ok(int x, int y) { return x >= 0 && y >= 0 && x < MH_PW && y < MH_PH; }
static inline int farm_till(MhFarm *f, int x, int y) { if (!farm_ok(x, y)) return 0; MhPlot *p = &f->p[y * MH_PW + x]; if (p->state != P_GRASS) return 0; p->state = P_TILLED; return 1; }
static inline int farm_plant(MhFarm *f, int x, int y, int seed_item) { if (!farm_ok(x, y) || seed_item <= 0 || seed_item >= IT_NITEMS || MH_ITEMS[seed_item].kind != K_SEED) return 0; MhPlot *p = &f->p[y * MH_PW + x]; if (p->state != P_TILLED) return 0; p->state = P_PLANTED; p->crop = MH_ITEMS[seed_item].crop; p->age = 0; p->watered = 0; return 1; }
static inline int farm_water(MhFarm *f, int x, int y) { if (!farm_ok(x, y)) return 0; MhPlot *p = &f->p[y * MH_PW + x]; if (p->state == P_GRASS || p->watered) return 0; p->watered = 1; return 1; }
static inline int farm_ripe(const MhPlot *p) { return p->state == P_PLANTED && p->age >= MH_CROPS[p->crop].days; }
static inline int farm_harvest(MhFarm *f, int x, int y, int *item, int *n) { if (!farm_ok(x, y)) return 0; MhPlot *p = &f->p[y * MH_PW + x]; if (!farm_ripe(p)) return 0; *item = MH_CROPS[p->crop].yield_item; *n = MH_CROPS[p->crop].yield_n; p->state = P_TILLED; p->crop = p->age = 0; p->watered = 0; return 1; }
static inline void farm_newday(MhFarm *f) { for (int i = 0; i < MH_PW * MH_PH; i++) { MhPlot *p = &f->p[i]; if (p->state == P_PLANTED && p->watered && p->age < MH_CROPS[p->crop].days) p->age++; p->watered = 0; } }

/* ---------------------------------------------------------------- the touch keyboard (naming yourself, the farm and the animals) */
#define MH_NAME 12
typedef struct { char s[MH_NAME + 1]; int len, shift; } MhText;
static const char MH_KB_ROWS[4][11] = { "QWERTYUIOP", "ASDFGHJKL'", "ZXCVBNM.-!", "0123456789" };
enum { KB_BACK = 1, KB_SHIFT, KB_SPACE, KB_OK };
static inline int text_key(MhText *t, int key) {      /* key: ASCII letter, or KB_*; returns 1 when OK is pressed on a non-empty name */
    if (key == KB_BACK) { if (t->len) t->s[--t->len] = 0; return 0; } if (key == KB_SHIFT) { t->shift ^= 1; return 0; } if (key == KB_OK) return t->len > 0;
    if (key == KB_SPACE) key = ' '; if (t->len >= MH_NAME || key < 32 || key > 126) return 0;
    if (key >= 'A' && key <= 'Z' && !(t->shift || t->len == 0 || t->s[t->len - 1] == ' ')) key += 32;     /* capitals at the start of a word, or with shift */
    t->s[t->len++] = (char)key; t->s[t->len] = 0; if (t->shift) t->shift = 0; return 0; }

/* ---------------------------------------------------------------- map pins (tap the aerial map to mark a spot, tap a pin to remove it) */
#define MH_PINS 8
typedef struct { int16_t x, y; uint8_t on, col; } MhPin;
static inline int pin_toggle(MhPin *p, int x, int y, int radius) { for (int i = 0; i < MH_PINS; i++) if (p[i].on && (p[i].x - x) * (p[i].x - x) + (p[i].y - y) * (p[i].y - y) <= radius * radius) { p[i].on = 0; return -1; }
    for (int i = 0; i < MH_PINS; i++) if (!p[i].on) { p[i].on = 1; p[i].x = (int16_t)x; p[i].y = (int16_t)y; p[i].col = (uint8_t)(i % 4); return i; } return -2; }

/* ---------------------------------------------------------------- the whole save */
typedef struct { uint8_t fed, love; } MhPet;      /* fed today (0/1), how much the guinea pig likes the farmer (0..255) */
typedef struct { char magic[4]; uint8_t ver, hr; uint16_t gold; char player[MH_NAME + 1], farm[MH_NAME + 1]; char pig[3][MH_NAME + 1]; MhClock clk; MhBox bag, chest, bin; MhFarm farm_plots; MhPin pins[MH_PINS]; int16_t px, pz; uint8_t tool; uint8_t quest[4]; MhPet pet[3]; uint16_t debt; uint8_t beat, ext, ending; } MhSave;   /* debt: gold still owed to the bank; beat: next story beat; ext: extension used; ending: 0 playing, 1 paid off, 2 foreclosed */
static int mh_gold0 = 250; static uint16_t mh_debt0 = 2000; static uint8_t mh_deadline = 28;   /* the loan: owed at the start (0 = no loan) and the day it is due */ static uint8_t mh_start[8][2] = { { IT_HOE, 1 }, { IT_CAN, 1 }, { IT_TURNIP_SEED, 12 }, { IT_PUMPKIN_SEED, 4 }, { IT_CARROT_SEED, 6 }, { 0, 0 }, { 0, 0 }, { 0, 0 } };
static inline void save_defaults(MhSave *s) {
    memset(s, 0, sizeof *s); memcpy(s->magic, "MHDS", 4); s->ver = 3; s->gold = (uint16_t)mh_gold0; s->debt = mh_debt0; clock_init(&s->clk);
    for (int i = 0; i < 8; i++) if (mh_start[i][0]) box_add(&s->bag, mh_start[i][0], mh_start[i][1]);
    box_add(&s->chest, IT_HAY, 10); box_add(&s->chest, IT_FLOWER, 3); box_add(&s->bag, IT_ROD, 1); }
/* ---------------------------------------------------------------- the MHDT game-data block the studio patches into the ROM (layout: kit/nrmoonlight.js)
 * 0 ver(1) 1 items(12) 2 crops(3) 3 frames-per-minute 4..5 start gold 6..15 pad | items 12 x 20: name[12] sell u16 stack u8 pad col u16 pad2 | crops 3 x 16: name[10] days yield col u16 pad2 | start bag 8 x (id,n) */
#define MHDT_BYTES 320
/* the people of the hollow: optional second part of the MHDT block (bytes 320..831), 4 x 128: name[12] shirt u16 pants u16 x i8 z i8 pad2 lines 3 x 36 */
#define MHDT_NPC_BASE 320
#define MHDT_BYTES_FULL 832
/* errands the people ask for: bytes 832..1151, 4 x 80: giver (person index, 255 = none) item count pad reward u16 pad2 ask[36] thanks[36] */
#define MH_LINE_Q 36
#define MHDT_QUEST_BASE 832
#define MHDT_BYTES_QUEST 1152
#define MH_NQUEST 4
typedef struct { uint8_t giver, item, count; uint16_t reward; char ask[MH_LINE_Q + 1], thanks[MH_LINE_Q + 1]; } MhQuest;
#define MH_NNPC 4
#define MH_LINE 36
typedef struct { char name[13]; uint16_t shirt, pants; int8_t x, z; char line[3][MH_LINE + 1]; } MhNpc;
#define MH_QDEF(g, it, n, r, a, t) { g, it, n, r, a, t }
static MhNpc mh_npc[MH_NNPC] = {
    { "REBECCA", 0x7c1f & 0x7fff, 0x4a52, -4, 9, { "HI STEVE. THE TURNIPS LOOK GOOD.", "WATER DAILY OR THEY WILL NOT GROW.", "I WILL BRING LUNCH OUT LATER." } },
    { "AUSTIN", 0x2a60, 0x4210, 6, 10, { "NICE FARM. THE PIGS LOVE IT HERE.", "SELL PUMPKINS, THEY PAY THE MOST.", "COME BY THE ROAD ANY TIME." } },
    { "JOE", 0x5294, 0x2d6b, 14, -6, { "HEY NEIGHBOR. QUIET MORNING.", "THE BIN PAYS OUT WHEN THE DAY ENDS.", "DON'T STAY UP TOO LATE." } },
    { "", 0, 0, 0, 0, { "", "", "" } } };
static MhQuest mh_quest[MH_NQUEST] = {
    MH_QDEF(0, 6, 3, 120, "CAN YOU BRING ME 3 TURNIPS?", "THANK YOU! THESE ARE PERFECT."),
    MH_QDEF(1, 7, 2, 250, "I NEED 2 PUMPKINS FOR A PIE.", "GREAT PUMPKINS. HERE IS YOUR PAY."),
    MH_QDEF(2, 11, 3, 80, "GOT 3 WILDFLOWERS? I WANT A BUNCH.", "THEY SMELL GREAT. TAKE THIS."),
    MH_QDEF(255, 0, 0, 0, "", "") };
/* fishing: roll 0..99 gives nothing (30), a fish (60) or old wood (10) */
static inline int mh_fish_roll(int r) { return r < 30 ? IT_NONE : r < 90 ? IT_FISH : IT_WOOD; }
static inline int mh_apply(const uint8_t *d, unsigned n) {
    if (!d || n < MHDT_BYTES || d[0] != 1 || d[1] != MH_DATA_ITEMS - 1 || d[2] != 3) return 0;
    if (d[3] >= 8) mh_minf = d[3]; mh_gold0 = d[4] | d[5] << 8; if (d[9] == 1) { mh_debt0 = (uint16_t)(d[6] | d[7] << 8); mh_deadline = d[8] >= 7 ? d[8] : 7; }   /* d[9] = 1: this block carries the loan (older blocks keep the built-in loan) */
    for (int i = 1; i < MH_DATA_ITEMS; i++) { const uint8_t *p = d + 16 + (i - 1) * 20; memcpy(MH_ITEMS[i].name, p, 12); MH_ITEMS[i].name[12] = 0; MH_ITEMS[i].sell = (uint16_t)(p[12] | p[13] << 8); if (p[14] >= 1 && p[14] <= 99) MH_ITEMS[i].stack = p[14]; MH_ITEMS[i].col = (uint16_t)((p[16] | p[17] << 8) | 0x8000); MH_ITEMS[i].buy = (uint16_t)(p[18] | p[19] << 8); }
    for (int i = 1; i < 4; i++) { const uint8_t *p = d + 16 + 240 + (i - 1) * 16; memcpy(MH_CROPS[i].name, p, 9); MH_CROPS[i].name[9] = 0; if (p[10] >= 1) MH_CROPS[i].days = p[10]; if (p[11] >= 1) MH_CROPS[i].yield_n = p[11]; MH_CROPS[i].col = (uint16_t)((p[12] | p[13] << 8) | 0x8000); }
    for (int i = 0; i < 8; i++) { uint8_t id = d[16 + 240 + 48 + i * 2], c = d[16 + 240 + 48 + i * 2 + 1]; mh_start[i][0] = id < IT_NITEMS ? id : 0; mh_start[i][1] = c; }
    if (n >= MHDT_BYTES_FULL) for (int i = 0; i < MH_NNPC; i++) { const uint8_t *p = d + MHDT_NPC_BASE + i * 128; MhNpc *q = &mh_npc[i];
        memcpy(q->name, p, 12); q->name[12] = 0; q->shirt = (uint16_t)(p[12] | p[13] << 8); q->pants = (uint16_t)(p[14] | p[15] << 8); q->x = (int8_t)p[16]; q->z = (int8_t)p[17];
        for (int k = 0; k < 3; k++) { memcpy(q->line[k], p + 20 + k * MH_LINE, MH_LINE); q->line[k][MH_LINE] = 0; } }
    if (n >= MHDT_BYTES_QUEST) for (int i = 0; i < MH_NQUEST; i++) { const uint8_t *p = d + MHDT_QUEST_BASE + i * 80; MhQuest *q = &mh_quest[i];
        q->giver = p[0]; q->item = p[1] < IT_NITEMS ? p[1] : 0; q->count = p[2]; q->reward = (uint16_t)(p[4] | p[5] << 8);
        memcpy(q->ask, p + 8, MH_LINE_Q); q->ask[MH_LINE_Q] = 0; memcpy(q->thanks, p + 8 + MH_LINE_Q, MH_LINE_Q); q->thanks[MH_LINE_Q] = 0; }
    return 1; }
/* an errand: status 0 not asked, 1 asked, 2 done. Returns 0 = just asked/still waiting, 1 = handed in (paid) */
static inline int quest_talk(MhSave *s, int qi, int *gold_out) {
    MhQuest *q = &mh_quest[qi]; if (q->giver == 255 || !q->item || !q->count) return 0;
    if (s->quest[qi] == 0) { s->quest[qi] = 1; return 0; }
    if (s->quest[qi] == 1 && box_count(&s->bag, q->item) >= q->count) {
        int need = q->count; for (int i = 0; i < MH_SLOTS && need > 0; i++) if (s->bag.s[i].id == q->item) { int t = s->bag.s[i].n < need ? s->bag.s[i].n : need; s->bag.s[i].n -= t; need -= t; if (s->bag.s[i].n <= 0) s->bag.s[i].id = s->bag.s[i].n = 0; }
        s->gold = (uint16_t)(s->gold + q->reward > 65535 ? 65535 : s->gold + q->reward); s->quest[qi] = 2; if (gold_out) *gold_out = q->reward; return 1; }
    return 0; }
/* the shipping bin pays out when the day ends */
static inline int bin_sell_all(MhBox *b) { int g = 0; for (int i = 0; i < MH_SLOTS; i++) if (b->s[i].id) { g += MH_ITEMS[b->s[i].id].sell * b->s[i].n; b->s[i].id = b->s[i].n = 0; } return g; }
/* ---------------------------------------------------------------- animal care and the shop
 * Feed a guinea pig a HAY from the bag once a day: fed pigs grow fonder (love +15); a pig that is fed and loves you (>= MH_PET_GIFT) digs up a WILDFLOWER into the chest
 * overnight; a pig that was not fed loses love (-10).  The shop sells whatever item has a buy price: MH_SHOP lists the order of its four shelves. */
#define MH_PET_GIFT 60
static int mh_pet_gain = 15, mh_pet_loss = 10;
static inline int pet_feed(MhSave *s, int i, int bag_slot) {       /* 0 = not holding hay, 1 = fed, 2 = already fed today */
    if (i < 0 || i >= 3 || bag_slot < 0 || bag_slot >= MH_SLOTS || s->bag.s[bag_slot].id != IT_HAY) return 0;
    if (s->pet[i].fed) return 2; box_take1(&s->bag, bag_slot); s->pet[i].fed = 1; return 1; }
static inline int pets_newday(MhSave *s) {                           /* returns how many pigs left a gift */
    int gifts = 0;
    for (int i = 0; i < 3; i++) { MhPet *p = &s->pet[i];
        if (p->fed) { int l = p->love + mh_pet_gain; p->love = (uint8_t)(l > 255 ? 255 : l); if (p->love >= MH_PET_GIFT && box_add(&s->chest, IT_FLOWER, 1) == 0) gifts++; }
        else p->love = (uint8_t)(p->love > mh_pet_loss ? p->love - mh_pet_loss : 0);
        p->fed = 0; }
    return gifts; }
static const uint8_t MH_SHOP[4] = { IT_TURNIP_SEED, IT_CARROT_SEED, IT_PUMPKIN_SEED, IT_HAY };
enum { BUY_OK, BUY_NOT_SOLD, BUY_POOR, BUY_FULL };
static inline int shop_buy(MhSave *s, int item) {
    if (item <= 0 || item >= IT_NITEMS || !MH_ITEMS[item].buy) return BUY_NOT_SOLD;
    if (s->gold < MH_ITEMS[item].buy) return BUY_POOR; if (box_add(&s->bag, item, 1)) return BUY_FULL;
    s->gold = (uint16_t)(s->gold - MH_ITEMS[item].buy); return BUY_OK; }
/* ---------------------------------------------------------------- the story: the bank loan on the land
 * Steve and Rebecca owe the Holler Savings Bank mh_debt0 gold by day mh_deadline.  Payments are made at the bank post by the road.  Each quarter paid triggers a story beat
 * (a person says a line); paying it all off ends the story happily and play continues.  Miss the due day and the bank adds 10% and gives 14 more days, once; miss that and the land is lost. */
#define MH_NBEAT 4
typedef struct { uint8_t pct, who; char line[MH_LINE + 1]; } MhBeat;
static MhBeat mh_beat[MH_NBEAT] = { { 25, 0, "WE PAID A QUARTER! I KNEW WE COULD." }, { 50, 1, "HALFWAY THERE. THE BANK IS SWEATING." }, { 75, 2, "ALMOST FREE. KEEP SELLING PUMPKINS." }, { 100, 0, "THE LAND IS OURS, STEVE. FOR GOOD." } };
static inline int bank_deadline(const MhSave *s) { return mh_deadline + s->ext * 14; }
static inline int bank_pct(const MhSave *s) { if (!mh_debt0) return 100; int d = s->debt > mh_debt0 ? mh_debt0 : s->debt; return (int)((mh_debt0 - d) * 100 / mh_debt0); }
static inline int bank_pay(MhSave *s, int amount, int *beat) {   /* gold paid; *beat = a story beat just reached (-1 none) */
    if (beat) *beat = -1; if (!mh_debt0 || s->debt == 0 || amount <= 0) return 0;
    int p = amount; if (p > s->gold) p = s->gold; if (p > s->debt) p = s->debt; if (p <= 0) return 0;
    s->gold = (uint16_t)(s->gold - p); s->debt = (uint16_t)(s->debt - p);
    int pc = bank_pct(s); while (s->beat < MH_NBEAT && pc >= mh_beat[s->beat].pct) { if (beat) *beat = s->beat; s->beat++; }
    if (s->debt == 0) s->ending = 1; return p; }
static inline int bank_dayend(MhSave *s) {   /* call after the day counter went up: 0 nothing, 1 extension, 2 foreclosure */
    if (!mh_debt0 || s->debt == 0 || s->ending || s->clk.day <= bank_deadline(s)) return 0;
    if (s->ext == 0) { s->ext = 1; s->debt = (uint16_t)(s->debt + s->debt / 10); return 1; }
    s->ending = 2; return 2; }
static inline int save_valid(const MhSave *s) { return !memcmp(s->magic, "MHDS", 4) && s->ver == 3 && s->clk.day >= 1 && s->clk.min >= MH_DAY_START && s->clk.min <= MH_DAY_END; }

/* cook the first recipe the bag can pay for; returns the dish, or 0 (nothing cooked, bag unchanged, or no room for the dish) */
static inline int mh_cook(MhBox *b) {
    for (int r = 0; r < 3; r++) { int a = MH_RECIPES[r][0], c = MH_RECIPES[r][1], d = MH_RECIPES[r][2];
        if (box_count(b, a) >= 1 && box_count(b, c) >= 1) { MhBox t = *b; box_remove(&t, a, 1); box_remove(&t, c, 1); if (box_add(&t, d, 1)) return 0; *b = t; return d; } }
    return 0;
}

/* ---------------------------------------------------------------- hearts, gifts and marriage (the 20 villagers)
 * Talking once a day (+4) and one gift a day (+3..+24, a wildflower is best) raise a villager's affection 0..255; every 25 is a heart (10 max).
 * At 8 hearts, a villager accepts a wildflower with an iron ore ring when you are not married yet: the spouse then leaves an egg in the chest each morning.
 * Kept in its own small block after the save so older save files still load. */
#define MH_NLOVE 20
#define MH_LOVE_MAGIC 0x4c4f5645u
typedef struct { uint8_t aff[MH_NLOVE], gift_day[MH_NLOVE], talk_day[MH_NLOVE], spouse, wed_day; } MhLove;   /* spouse: 0 = single, else villager index + 1 */
static inline int love_hearts(const MhLove *l, int v) { int h = l->aff[v] / 25; return h > 10 ? 10 : h; }
static inline uint8_t love_dayk(int day) { return (uint8_t)(day % 250 + 1); }
static inline int love_talk(MhLove *l, int v, int day) { if (v < 0 || v >= MH_NLOVE || l->talk_day[v] == love_dayk(day)) return 0; l->talk_day[v] = love_dayk(day); int a = l->aff[v] + 4; l->aff[v] = (uint8_t)(a > 255 ? 255 : a); return 4; }
static inline int love_gift_value(int item) { if (item <= 0 || item >= IT_NITEMS) return 0; if (item == IT_FLOWER) return 20; int k = MH_ITEMS[item].kind; if (k != K_CROP && k != K_GOODS) return 0; int g = MH_ITEMS[item].sell / 6; return g < 3 ? 3 : g > 24 ? 24 : g; }
static inline int love_gift(MhLove *l, int v, int item, int day) {   /* gain, 0 = not a gift, -1 = already given one today */
    int g = love_gift_value(item); if (!g || v < 0 || v >= MH_NLOVE) return 0; if (l->gift_day[v] == love_dayk(day)) return -1;
    l->gift_day[v] = love_dayk(day); int a = l->aff[v] + g; l->aff[v] = (uint8_t)(a > 255 ? 255 : a); return g; }
static inline int love_can_propose(const MhLove *l, int v, const MhBox *bag) { return !l->spouse && v >= 0 && v < MH_NLOVE && love_hearts(l, v) >= 8 && box_count(bag, IT_FLOWER) >= 1 && box_count(bag, IT_ORE) >= 1; }
static inline int love_propose(MhLove *l, int v, MhBox *bag, int day) {   /* 0 = accepted, 1 = married already, 2 = not enough hearts, 3 = need a wildflower and an iron ore */
    if (l->spouse) return 1; if (v < 0 || v >= MH_NLOVE || love_hearts(l, v) < 8) return 2; if (box_count(bag, IT_FLOWER) < 1 || box_count(bag, IT_ORE) < 1) return 3;
    box_remove(bag, IT_FLOWER, 1); box_remove(bag, IT_ORE, 1); l->spouse = (uint8_t)(v + 1); l->wed_day = love_dayk(day); return 0; }
static inline int love_newday(const MhLove *l, MhBox *chest) { if (!l->spouse) return 0; return box_add(chest, IT_EGG, 1) == 0; }   /* 1 = an egg was left */
