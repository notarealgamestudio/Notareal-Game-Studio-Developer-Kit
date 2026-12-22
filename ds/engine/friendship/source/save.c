// Friendship Bracelets (DS) - versioned save with a backup copy. Two identical records (main at 1024, backup at
// 4096) are written to the cartridge EEPROM (8 KB or 64 KB) or FLASH chip; each record has a magic, a format
// version, its length and a CRC32/FNV checksum. Loading falls back to the backup copy when the main record is
// damaged and restores the main copy from it. A newer/unknown format version is refused instead of misread.
// The method follows the ICW save code (ds/icw_source/source/save.c): try the chip first, keep a RAM mirror so
// saves still work in an emulator with no backup device, and never touch FAT.
#include "fb.h"
#include "fs_data.h"
#include <nds/card.h>
#include <stdio.h>
#include <string.h>

#define SV_MAGIC 0x31424646u     // "FFB1" (little endian: F F B 1)
#define SV_VER   1
#define SV_MAIN  1024u
#define SV_BAK   4096u
#define SV_MAX   3072

typedef struct __attribute__((packed)) { u8 kind, client, count, type, minq, style, rep, live; u16 pay, due, id; } SvOffer;

typedef struct __attribute__((packed)) {
    u32 magic; u16 ver, len; u32 crc;
    u16 day, min; s32 money_c, earned_c; u16 rep_c;
    u8 energy, chapter, venue, trend, district, ending, discovered, circles;
    u16 xp[FB_SK_N];
    char hero_name[16]; u8 hero[14];
    s16 px_cm, pz_cm, yaw_d;
    u16 inv[FB_COMP_N];
    struct { u8 slots[FB_MAX_SLOTS]; u8 len, type, clasp, stock, made_d, pat_i; u16 cord; char name[18]; u16 made_min; } ds[FB_MAX_DESIGNS];
    struct { u8 fam, like, trust, shared, tension, score, stage, met, chat, hang, gifts, lessons, worn, flags, cc;
             u16 last, ask_day, last_lesson, last_buy; } rel[FB_NPC_N];
    u8 learned[20];
    u16 prices[FB_MAX_DESIGNS];
    u16 done_comm, contests, contest_wins, gifts, handmade, rare_used, exhibitions, taught, hangouts, gatherings, collections, boutique_days, sales_count;
    u16 venue_day[6];
    u16 style_xp[24];
    SvOffer offers[FB_MAX_OFFERS], active[FB_MAX_OFFERS];
    u8 noffers, nactive, ndesigns, next_design, nstaff, pad0;
    u32 setup; u16 home; u16 last_host;
    struct { char name[16]; u8 skill, lvl, salary; } staff[FB_MAX_STAFF];
    u32 flags; u8 rival_respect[6]; u16 rival_last[6]; u16 last_offer_id;
} FbSave;

_Static_assert(sizeof(FbSave) <= SV_MAX, "FbSave does not fit the 3072-byte save record");

static u32 sv_crc(const u8 *p, u32 n)
{
    u32 h = 2166136261u;
    for (u32 i = 0; i < n; i++) { h ^= p[i]; h *= 16777619u; }
    return h;
}

char fb_save_status[48] = "NO SAVE YET";
// RAM mirror of the last packed record: keeps saves working in an emulator with no backup chip, and lets the
// headless test harness hand the exact packed record to a fresh process (stands in for the cartridge reader).
u8 fb_sv_ram[SV_MAX];
int fb_sv_ram_ok;

// ---- cartridge chip access (EEPROM 8 KB = type 2, 64 KB = type 3; 512 B = type 1 is too small for the record)
static int svt = -2;
static int sv_unit(int t) { return t == 2 ? 128 : (t == 3 ? 256 : 8); }
static int sv_probe(int t)
{
    static const u8 pat[8] = { 0x46, 0x42, 0x53, 0x56, 0xA5, 0x5A, 0x11, 0x22 };
    u8 w[256], back[256];
    u32 unit = sv_unit(t), at = (t == 1 ? 512u : (t == 3 ? 262144u : 8192u)) - unit;
    memset(w, 0, sizeof w); memcpy(w, pat, 8);
    memset(back, 0, sizeof back);
    if (t == 3) { cardEepromSectorErase(0); swiWaitForVBlank(); }
    cardWriteEeprom(at, w, unit, t);
    for (int i = 0; i < 3; i++) swiWaitForVBlank();
    cardReadEeprom(at, back, unit, t);
    return memcmp(back, pat, 8) ? 0 : t;
}
int fb_dbg_chip[4] = { -9, -9, -9, -9 };   // debug: [0] cardEepromGetType, [1] probe(2), [2] probe(1), [3] final
static int sv_type(void)
{
    if (svt > 0) return svt;
    if (svt == -2) {
        int t = cardEepromGetType();
        fb_dbg_chip[0] = t;
        if (t >= 1 && t <= 3) { svt = t; fb_dbg_chip[3] = t; return svt; }
    }
    static int probing;
    if (!probing) {
        probing = 1;
        int t = sv_probe(2);
        fb_dbg_chip[1] = t;
        if (!t) t = sv_probe(3);
        if (!t) t = sv_probe(1);
        fb_dbg_chip[2] = t;
        probing = 0;
        if (t > 0) svt = t;
    }
    fb_dbg_chip[3] = svt;
    return svt > 0 ? svt : -1;
}
static void chip_read_block(int t, u32 addr, u8 *buf, int len)
{
    int unit = sv_unit(t);
    for (int a = 0; a < len; a += unit) cardReadEeprom(addr + (u32)a, buf + a, unit, t);
}
static int chip_write_block(int t, u32 addr, const u8 *buf, int len)
{
    int unit = sv_unit(t);
    for (int a = 0; a < len; a += unit) cardWriteEeprom(addr + (u32)a, (void *)(buf + a), unit, t);
    for (int i = 0; i < 3; i++) swiWaitForVBlank();
    u8 back[SV_MAX];
    memset(back, 0, sizeof back);
    for (int a = 0; a < len; a += unit) cardReadEeprom(addr + (u32)a, back + a, unit, t);
    return memcmp(back, buf, (size_t)len) ? 0 : 1;
}

static int valid_rec(const FbSave *s)
{
    if (s->magic != SV_MAGIC) return 0;
    if (s->ver != SV_VER) return 0;
    if (s->len != sizeof(FbSave)) return 0;
    return s->crc == sv_crc((const u8 *)s + 12, sizeof(FbSave) - 12);
}

static void pack(FbSave *s)
{
    memset(s, 0, sizeof *s);
    s->magic = SV_MAGIC; s->ver = SV_VER; s->len = (u16)sizeof(FbSave);
    s->day = G.day; s->min = G.min; s->money_c = G.money_c; s->earned_c = G.earned_c; s->rep_c = G.rep_c;
    s->energy = G.energy; s->chapter = G.chapter; s->venue = G.venue; s->trend = G.trend; s->district = G.district;
    s->ending = G.ending; s->discovered = G.discovered; s->circles = G.circles;
    memcpy(s->xp, G.xp, sizeof s->xp);
    memcpy(s->hero_name, G.hero_name, sizeof s->hero_name);
    s->hero[0] = G.hero_skin; s->hero[1] = G.hero_hair; s->hero[2] = G.hero_hairc; s->hero[3] = G.hero_eyes;
    s->hero[4] = G.hero_makeup; s->hero[5] = G.hero_nails; s->hero[6] = G.hero_earrings; s->hero[7] = G.hero_glasses;
    s->hero[8] = G.hero_outfit; s->hero[9] = G.hero_build; s->hero[10] = G.hero_height; s->hero[11] = G.hero_shirt;
    s->hero[12] = G.hero_pants; s->hero[13] = G.hero_shoes;
    s->px_cm = (s16)(G.px * 100); s->pz_cm = (s16)(G.pz * 100); s->yaw_d = (s16)(G.yaw * 10);
    memcpy(s->inv, G.inv, sizeof s->inv);
    for (int i = 0; i < FB_MAX_DESIGNS; i++) {
        memcpy(s->ds[i].slots, G.designs[i].slots, FB_MAX_SLOTS);
        s->ds[i].len = G.designs[i].len; s->ds[i].type = G.designs[i].type; s->ds[i].clasp = G.designs[i].clasp;
        s->ds[i].stock = G.designs[i].stock; s->ds[i].made_d = G.designs[i].made_d; s->ds[i].pat_i = G.designs[i].pat_i;
        s->ds[i].cord = G.designs[i].cord; memcpy(s->ds[i].name, G.designs[i].name, sizeof s->ds[i].name); s->ds[i].made_min = G.designs[i].made_min;
    }
    for (int i = 0; i < FB_NPC_N; i++) {
        FbRel *r = &G.rel[i];
        s->rel[i].fam = (u8)(r->fam + .5f); s->rel[i].like = (u8)(r->like + .5f); s->rel[i].trust = (u8)(r->trust + .5f);
        s->rel[i].shared = (u8)(r->shared + .5f); s->rel[i].tension = (u8)(r->tension + .5f); s->rel[i].score = (u8)(r->score + .5f);
        s->rel[i].stage = r->stage; s->rel[i].met = r->met; s->rel[i].chat = r->chat; s->rel[i].hang = r->hang;
        s->rel[i].gifts = r->gifts; s->rel[i].lessons = r->lessons; s->rel[i].worn = r->worn; s->rel[i].flags = r->flags;
        s->rel[i].cc = (u8)((r->c_chat & 15) | ((r->c_hang & 15) << 4));
        s->rel[i].last = r->last; s->rel[i].ask_day = r->ask_day; s->rel[i].last_lesson = r->last_lesson; s->rel[i].last_buy = r->last_buy;
    }
    memcpy(s->learned, G.learned, sizeof s->learned);
    memcpy(s->prices, G.prices, sizeof s->prices);
    s->done_comm = G.done_comm; s->contests = G.contests; s->contest_wins = G.contest_wins; s->gifts = G.gifts; s->handmade = G.handmade;
    s->rare_used = G.rare_used; s->exhibitions = G.exhibitions; s->taught = G.taught; s->hangouts = G.hangouts; s->gatherings = G.gatherings;
    s->collections = G.collections; s->boutique_days = G.boutique_days; s->sales_count = G.sales_count;
    memcpy(s->venue_day, G.venue_day, sizeof s->venue_day);
    memcpy(s->style_xp, G.style_xp, sizeof s->style_xp);
    for (int i = 0; i < FB_MAX_OFFERS; i++) {
        FbOffer *a = &G.offers[i]; SvOffer *b = &s->offers[i];
        b->kind = a->kind; b->client = a->client; b->count = a->count; b->type = a->type; b->minq = a->minq; b->style = a->style;
        b->rep = a->rep; b->pay = a->pay; b->due = a->due; b->id = a->id; b->live = 1;
        a = &G.active[i]; b = &s->active[i];
        b->kind = a->kind; b->client = a->client; b->count = a->count; b->type = a->type; b->minq = a->minq; b->style = a->style;
        b->rep = a->rep; b->pay = a->pay; b->due = a->due; b->id = a->id; b->live = 1;
    }
    s->noffers = G.noffers; s->nactive = G.nactive; s->ndesigns = G.ndesigns; s->next_design = G.next_design; s->nstaff = G.nstaff;
    s->setup = G.setup; s->home = G.home; s->last_host = G.last_host;
    for (int i = 0; i < FB_MAX_STAFF; i++) {
        memcpy(s->staff[i].name, G.staff[i].name, sizeof s->staff[i].name);
        s->staff[i].skill = G.staff[i].skill; s->staff[i].lvl = G.staff[i].lvl; s->staff[i].salary = G.staff[i].salary;
    }
    s->flags = G.flags;
    memcpy(s->rival_respect, G.rival_respect, sizeof s->rival_respect);
    memcpy(s->rival_last, G.rival_last, sizeof s->rival_last);
    s->last_offer_id = G.last_offer_id;
    s->crc = sv_crc((const u8 *)s + 12, sizeof(FbSave) - 12);
}

static void unpack(const FbSave *s)
{
    // keep the transient shop counters and the message, everything else comes from the record
    u8 shop_used[FB_COMP_N]; char msg[96]; u16 msg_t;
    memcpy(shop_used, G.shop_used, sizeof shop_used); memcpy(msg, G.msg, sizeof msg); msg_t = G.msg_t;
    memset(&G, 0, sizeof G);
    G.day = s->day; G.min = s->min; G.money_c = s->money_c; G.earned_c = s->earned_c; G.rep_c = s->rep_c;
    G.energy = s->energy; G.chapter = s->chapter; G.venue = s->venue; G.trend = s->trend; G.district = s->district;
    G.ending = s->ending; G.discovered = s->discovered; G.circles = s->circles;
    memcpy(G.xp, s->xp, sizeof G.xp);
    memcpy(G.hero_name, s->hero_name, sizeof G.hero_name); G.hero_name[15] = 0;
    G.hero_skin = s->hero[0]; G.hero_hair = s->hero[1]; G.hero_hairc = s->hero[2]; G.hero_eyes = s->hero[3];
    G.hero_makeup = s->hero[4]; G.hero_nails = s->hero[5]; G.hero_earrings = s->hero[6]; G.hero_glasses = s->hero[7];
    G.hero_outfit = s->hero[8]; G.hero_build = s->hero[9]; G.hero_height = s->hero[10]; G.hero_shirt = s->hero[11];
    G.hero_pants = s->hero[12]; G.hero_shoes = s->hero[13];
    G.px = s->px_cm / 100.0f; G.pz = s->pz_cm / 100.0f; G.yaw = s->yaw_d / 10.0f;
    memcpy(G.inv, s->inv, sizeof G.inv);
    for (int i = 0; i < FB_MAX_DESIGNS; i++) {
        memcpy(G.designs[i].slots, s->ds[i].slots, FB_MAX_SLOTS);
        G.designs[i].len = s->ds[i].len; G.designs[i].type = s->ds[i].type; G.designs[i].clasp = s->ds[i].clasp;
        G.designs[i].stock = s->ds[i].stock; G.designs[i].made_d = s->ds[i].made_d; G.designs[i].pat_i = s->ds[i].pat_i;
        G.designs[i].cord = s->ds[i].cord; memcpy(G.designs[i].name, s->ds[i].name, sizeof G.designs[i].name); G.designs[i].name[17] = 0;
        G.designs[i].made_min = s->ds[i].made_min;
    }
    for (int i = 0; i < FB_NPC_N; i++) {
        FbRel *r = &G.rel[i];
        r->fam = s->rel[i].fam; r->like = s->rel[i].like; r->trust = s->rel[i].trust; r->shared = s->rel[i].shared;
        r->tension = s->rel[i].tension; r->score = s->rel[i].score; r->stage = s->rel[i].stage; r->met = s->rel[i].met;
        r->chat = s->rel[i].chat; r->hang = s->rel[i].hang; r->gifts = s->rel[i].gifts; r->lessons = s->rel[i].lessons;
        r->worn = s->rel[i].worn; r->flags = s->rel[i].flags; r->c_chat = s->rel[i].cc & 15; r->c_hang = s->rel[i].cc >> 4;
        r->last = s->rel[i].last; r->ask_day = s->rel[i].ask_day; r->last_lesson = s->rel[i].last_lesson; r->last_buy = s->rel[i].last_buy;
    }
    memcpy(G.learned, s->learned, sizeof G.learned);
    memcpy(G.prices, s->prices, sizeof G.prices);
    G.done_comm = s->done_comm; G.contests = s->contests; G.contest_wins = s->contest_wins; G.gifts = s->gifts; G.handmade = s->handmade;
    G.rare_used = s->rare_used; G.exhibitions = s->exhibitions; G.taught = s->taught; G.hangouts = s->hangouts; G.gatherings = s->gatherings;
    G.collections = s->collections; G.boutique_days = s->boutique_days; G.sales_count = s->sales_count;
    memcpy(G.venue_day, s->venue_day, sizeof G.venue_day);
    memcpy(G.style_xp, s->style_xp, sizeof G.style_xp);
    for (int i = 0; i < FB_MAX_OFFERS; i++) {
        const SvOffer *a = &s->offers[i]; FbOffer *b = &G.offers[i];
        b->kind = a->kind; b->client = a->client; b->count = a->count; b->type = a->type; b->minq = a->minq; b->style = a->style;
        b->rep = a->rep; b->pay = a->pay; b->due = a->due; b->id = a->id; b->live = 1;
        a = &s->active[i]; b = &G.active[i];
        b->kind = a->kind; b->client = a->client; b->count = a->count; b->type = a->type; b->minq = a->minq; b->style = a->style;
        b->rep = a->rep; b->pay = a->pay; b->due = a->due; b->id = a->id; b->live = 1;
    }
    G.noffers = s->noffers > FB_MAX_OFFERS ? FB_MAX_OFFERS : s->noffers;
    G.nactive = s->nactive > FB_MAX_OFFERS ? FB_MAX_OFFERS : s->nactive;
    G.ndesigns = s->ndesigns > FB_MAX_DESIGNS ? FB_MAX_DESIGNS : s->ndesigns;
    G.next_design = s->next_design; G.nstaff = s->nstaff > FB_MAX_STAFF ? FB_MAX_STAFF : s->nstaff;
    G.setup = s->setup; G.home = s->home; G.last_host = s->last_host;
    for (int i = 0; i < FB_MAX_STAFF; i++) {
        memcpy(G.staff[i].name, s->staff[i].name, sizeof G.staff[i].name); G.staff[i].name[15] = 0;
        G.staff[i].skill = s->staff[i].skill; G.staff[i].lvl = s->staff[i].lvl; G.staff[i].salary = s->staff[i].salary;
    }
    G.flags = s->flags;
    memcpy(G.rival_respect, s->rival_respect, sizeof G.rival_respect);
    memcpy(G.rival_last, s->rival_last, sizeof G.rival_last);
    G.last_offer_id = s->last_offer_id;
    memcpy(G.shop_used, shop_used, sizeof shop_used); memcpy(G.msg, msg, sizeof msg); G.msg_t = msg_t;
    G.energy = G.energy > 100 ? 100 : G.energy;
    fb_clock_min = G.min; fb_day_no = G.day;
}

void fb_save_note(const char *s) { snprintf(fb_save_status, sizeof fb_save_status, "%s", s); }

int fb_save(void)
{
    static FbSave sv;
    pack(&sv);
    int t = sv_type();
    int main_ok = 0, bak_ok = 0;
    if (t == 2 || t == 3) {
        if (t == 3) cardEepromSectorErase(0);     // FLASH: erase before rewriting both copies
        main_ok = chip_write_block(t, SV_MAIN, (const u8 *)&sv, sizeof sv);
        bak_ok = chip_write_block(t, SV_BAK, (const u8 *)&sv, sizeof sv);
    }
    memcpy(fb_sv_ram, &sv, sizeof sv); fb_sv_ram_ok = 1;
    if (main_ok && bak_ok) fb_save_note("SAVED. BACKUP COPY OK.");
    else if (main_ok) fb_save_note("SAVED. BACKUP FAILED.");
    else if (t > 0) fb_save_note(t == 1 ? "SAVED TO RAM (CHIP TOO SMALL)." : "SAVED TO RAM (CHIP WRITE FAILED).");
    else fb_save_note("SAVED TO RAM ONLY (NO CHIP).");
    return main_ok || t <= 0 || t == 1;
}

int fb_save_exists(void)
{
    static FbSave sv;
    int t = sv_type();
    if (t == 2 || t == 3) {
        chip_read_block(t, SV_MAIN, (u8 *)&sv, sizeof sv);
        if (valid_rec(&sv)) return 1;
        chip_read_block(t, SV_BAK, (u8 *)&sv, sizeof sv);
        return valid_rec(&sv);
    }
    return fb_sv_ram_ok && valid_rec((const FbSave *)fb_sv_ram);
}

int fb_load(void)
{
    static FbSave sv, bk;
    int t = sv_type();
    int have_main = 0, have_bak = 0;
    if (t == 2 || t == 3) {
        chip_read_block(t, SV_MAIN, (u8 *)&sv, sizeof sv);
        have_main = valid_rec(&sv);
        if (!have_main) {
            chip_read_block(t, SV_BAK, (u8 *)&bk, sizeof bk);
            have_bak = valid_rec(&bk);
            if (have_bak) {
                unpack(&bk);
                if (chip_write_block(t, SV_MAIN, (const u8 *)&bk, sizeof bk)) fb_save_note("RESTORED FROM BACKUP COPY.");
                else fb_save_note("LOADED THE BACKUP COPY.");
                return 1;
            }
        }
    }
    if (have_main) { unpack(&sv); fb_save_note("LOADED."); return 1; }
    if (fb_sv_ram_ok && valid_rec((const FbSave *)fb_sv_ram)) { unpack((const FbSave *)fb_sv_ram); fb_save_note("LOADED FROM RAM."); return 1; }
    return 0;
}
