/* Super Moonlight Holler - battery save (64KB SRAM, four slots of 16KB: slots 0-1 in bank $70, 2-3 in $71).
   Written every night when you sleep. A save from before the slots sits at $70:0000, which is slot 1. */
#include <snes.h>
#include <string.h>
#include "game.h"

#define MAGIC0 0x4D53   /* "SM" */
#define MAGIC1 0x000D   /* save format version (0x000C: before the stranger update, 0x000B: before the Holler Road update) */
#define OLD_NPCS 16
#define OLD_AREAS 25

extern u8 heart_seen[NPC_COUNT];
extern u16 crop_pos[400];
extern u16 n_crops;
extern u16 moon_crown_got, arcade_champ;

static u16 off;
static u16 no_ext2;      /* a 0x000C save has no stranger-update block */
u16 save_size;
u16 save_slot;
#define SLOT_BYTES 0x4000
static u16 head[16];

static void io(void *p, u16 len, u16 load) {
    eng_src = (u16)p;
    eng_srcb = 0x7E;
    eng_dst = (save_slot & 1) * SLOT_BYTES + off;
    eng_sbank = 0x70 + (save_slot >> 1);
    eng_len = len;
    eng_ret = load;
    eng_sram();
    off += len;
}

/* old = 1 reads a 0x000B save: 16 villagers, 25 areas of forage flags, no extension block */
static void io_all(u16 load, u16 old) {
    u16 nn = old ? OLD_NPCS : NPC_COUNT;
    off = 0;
    io(head, sizeof(head), load);
    io(pl, sizeof(pl), load);
    io(tool_lv, sizeof(tool_lv), load);
    io(friend_pts, nn, load);
    io(met, nn, load);
    io(heart_seen, nn, load);
    io(pigs, sizeof(pigs), load);
    io(&fam, sizeof(fam), load);
    io(&life, old ? sizeof(life) - (AREA_COUNT - OLD_AREAS) : sizeof(life), load);
    io(&town, sizeof(town), load);
    io(sk_xp, sizeof(sk_xp), load);
    io(museum, sizeof(museum), load);
    io(&n_crops, 2, load);
    io(crop_pos, sizeof(crop_pos), load);
    io(farm_g, sizeof(farm_g), load);
    io(farm_o, sizeof(farm_o), load);
    io(farm_crop, sizeof(farm_crop), load);
    io(farm_age, sizeof(farm_age), load);
    if (!old) io(&ext, sizeof(ext), load);
    if (!old && !no_ext2) io(&ext2, sizeof(ext2), load);
    save_size = off;
}

u16 game_save(void) {
    head[0] = MAGIC0;
    head[1] = MAGIC1;
    head[2] = gold;
    head[3] = day;
    head[4] = season;
    head[5] = year;
    head[6] = weather;
    head[7] = weather_next;
    head[8] = can_water;
    head[9] = ship_value;
    head[10] = mine_deepest;
    head[11] = two_player;
    head[12] = moon_crown_got;
    head[13] = arcade_champ;
    head[14] = stand_week;
    io_all(0, 0);
    return 1;
}

extern void farm_mark_loaded(void);

/* what the slot picker shows: 0 = empty, else 1 + two_player; day/season/year and both names */
u16 slot_info[4];
u8 slot_name[2][10];
u16 slot_peek(u16 s) {
    u16 keep = save_slot, r = 0;
    save_slot = s;
    off = 0;
    io(head, sizeof(head), 1);
    if (head[0] == MAGIC0) {
        if (head[1] == MAGIC1) r = 1;
        if (head[1] == 0x000B || head[1] == 0x000C) r = 1;
    }
    if (r) {
        slot_info[0] = head[3];
        slot_info[1] = head[4];
        slot_info[2] = head[5];
        slot_info[3] = head[11];
        off = sizeof(head) + 87;
        io(slot_name[0], 10, 1);
        off = sizeof(head) + sizeof(pl[0]) + 87;
        io(slot_name[1], 10, 1);
        r = 1 + (head[11] ? 1 : 0);
    }
    save_slot = keep;
    return r;
}

void slot_erase(u16 s) {
    u16 keep = save_slot;
    save_slot = s;
    off = 0;
    memset(head, 0, sizeof(head));
    io(head, sizeof(head), 0);
    save_slot = keep;
}

/* peek = 1: only say whether there is a save */
u16 game_load(u16 peek) {
    off = 0;
    io(head, sizeof(head), 1);
    if (head[0] != MAGIC0 || (head[1] != MAGIC1 && head[1] != 0x000B && head[1] != 0x000C)) return 0;
    if (peek) return 1;
    if (head[1] == 0x000B) {
        /* an older save: the new villagers start as strangers, the new areas unforaged, the update fresh */
        memset(friend_pts, 0, NPC_COUNT);
        memset(met, 0, NPC_COUNT);
        memset(heart_seen, 0, NPC_COUNT);
        memset(life.forage_got, 0, AREA_COUNT);
        ext_new();
        io_all(1, 1);
    } else if (head[1] == 0x000C) {
        more_new();
        no_ext2 = 1;
        io_all(1, 0);
        no_ext2 = 0;
    } else io_all(1, 0);
    gold = head[2];
    day = head[3];
    season = head[4];
    year = head[5];
    weather = head[6];
    weather_next = head[7];
    can_water = head[8];
    ship_value = head[9];
    mine_deepest = head[10];
    two_player = head[11];
    moon_crown_got = head[12];
    arcade_champ = head[13];
    stand_week = head[14];
    mine_floor = 0;
    minutes = 0;
    farm_mark_loaded();
    return 1;
}
