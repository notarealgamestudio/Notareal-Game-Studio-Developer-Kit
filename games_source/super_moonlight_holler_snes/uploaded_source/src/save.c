/* Super Moonlight Holler - battery save (32KB SRAM): written every night when you sleep */
#include <snes.h>
#include <string.h>
#include "game.h"

#define MAGIC0 0x4D53   /* "SM" */
#define MAGIC1 0x000B   /* save format version */

extern u8 heart_seen[NPC_COUNT];
extern u16 crop_pos[400];
extern u16 n_crops;
extern u16 moon_crown_got, arcade_champ;

static u16 off;
static u16 head[16];

static void io(void *p, u16 len, u16 load) {
    eng_src = (u16)p;
    eng_srcb = 0x7E;
    eng_dst = off;
    eng_len = len;
    eng_ret = load;
    eng_sram();
    off += len;
}

static void io_all(u16 load) {
    off = 0;
    io(head, sizeof(head), load);
    io(pl, sizeof(pl), load);
    io(tool_lv, sizeof(tool_lv), load);
    io(friend_pts, NPC_COUNT, load);
    io(met, NPC_COUNT, load);
    io(heart_seen, NPC_COUNT, load);
    io(pigs, sizeof(pigs), load);
    io(&fam, sizeof(fam), load);
    io(&life, sizeof(life), load);
    io(&town, sizeof(town), load);
    io(sk_xp, sizeof(sk_xp), load);
    io(museum, sizeof(museum), load);
    io(&n_crops, 2, load);
    io(crop_pos, sizeof(crop_pos), load);
    io(farm_g, sizeof(farm_g), load);
    io(farm_o, sizeof(farm_o), load);
    io(farm_crop, sizeof(farm_crop), load);
    io(farm_age, sizeof(farm_age), load);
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
    io_all(0);
    return 1;
}

extern void farm_mark_loaded(void);

/* peek = 1: only say whether there is a save */
u16 game_load(u16 peek) {
    off = 0;
    io(head, sizeof(head), 1);
    if (head[0] != MAGIC0 || head[1] != MAGIC1) return 0;
    if (peek) return 1;
    io_all(1);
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
